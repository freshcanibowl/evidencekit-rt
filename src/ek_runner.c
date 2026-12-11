/*
 * ek_runner.c — EvidenceKit RT scenario runner
 *
 * Reads a fault-injection scenario from stdin (JSON lines, dependency-free
 * minimal parser) or runs the built-in self test with --selftest.
 *
 * Scenario event format (one JSON object per line):
 *   {"t": 0,   "op": "arm",       "window": 100}
 *   {"t": 5,   "op": "execute",   "cmd": 1}
 *   {"t": 90,  "op": "heartbeat", "window": 100}
 *   {"t": 10,  "op": "revoke"}
 *
 * Output: one receipt per line as JSON, plus a final summary line.
 * This is the evidence stream the host tool captures and reports on.
 */
#include "evidencekit_rt.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void print_receipt(const ek_receipt_t *r)
{
    printf("{\"decision\":\"%s\",\"t\":%llu,\"cmd\":%u,\"exec_count\":%u}\n",
           ek_decision_name(r->decision),
           (unsigned long long)r->now_ms, r->cmd_id, r->exec_count);
}

/* Minimal JSON-field extractor for the fixed event schema. Returns 0 on parse failure.
 * Matches `"key":` exactly — the value must start right after the colon, and the
 * match must begin at a key position (preceded by '{' or ','), so "total": never
 * satisfies a lookup for "t". */
static int jget_llu(const char *line, const char *key, unsigned long long *out)
{
    char pat[64];
    snprintf(pat, sizeof pat, "\"%s\":", key);
    const char *p = line;
    while ((p = strstr(p, pat)) != NULL) {
        const char prev = (p == line) ? '{' : *(p - 1);
        if (prev == '{' || prev == ',' || prev == ' ') {
            const char *v = p + strlen(pat);
            while (*v == ' ') v++;
            if (*v >= '0' && *v <= '9') {
                *out = strtoull(v, NULL, 10);
                return 1;
            }
        }
        p += 1;
    }
    return 0;
}

static void run_scenario_line(ek_supervisor_t *ek, const char *line, int lineno)
{
    unsigned long long t = 0, window = 0, cmd = 0;
    if (strstr(line, "\"op\": \"arm\"") || strstr(line, "\"op\":\"arm\"")) {
        if (!jget_llu(line, "t", &t) || !jget_llu(line, "window", &window)) goto malformed;
        ek_receipt_t r = ek_arm(ek, t, (uint32_t)window);
        print_receipt(&r);
        return;
    }
    if (strstr(line, "\"op\": \"execute\"") || strstr(line, "\"op\":\"execute\"")) {
        if (!jget_llu(line, "t", &t) || !jget_llu(line, "cmd", &cmd)) goto malformed;
        ek_receipt_t r = ek_execute(ek, t, (uint32_t)cmd);
        print_receipt(&r);
        return;
    }
    if (strstr(line, "\"op\": \"heartbeat\"") || strstr(line, "\"op\":\"heartbeat\"")) {
        if (!jget_llu(line, "t", &t) || !jget_llu(line, "window", &window)) goto malformed;
        ek_receipt_t r = ek_heartbeat(ek, t, (uint32_t)window);
        print_receipt(&r);
        return;
    }
    if (strstr(line, "\"op\": \"revoke\"") || strstr(line, "\"op\":\"revoke\"")) {
        if (!jget_llu(line, "t", &t)) goto malformed;
        ek_receipt_t r = ek_revoke(ek, t);
        print_receipt(&r);
        return;
    }
    if (strstr(line, "\"op\": \"reset\"") || strstr(line, "\"op\":\"reset\"")) {
        ek_init(ek);
        printf("{\"decision\":\"RESET\",\"t\":%llu,\"cmd\":0,\"exec_count\":0}\n", t);
        return;
    }
malformed:
    fprintf(stderr, "scenario error: line %d malformed: %s", lineno, line);
    exit(2);
}

static int selftest(void)
{
    ek_supervisor_t ek;
    ek_receipt_t r;
    int fails = 0;

#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("FAIL: %s\n", msg); fails++; } \
    else { printf("pass: %s\n", msg); } \
} while (0)

    /* R1: no action without ARM */
    ek_init(&ek);
    r = ek_execute(&ek, 0, 1);
    CHECK(r.decision == EK_DENY_REVOKED, "execute without arm is denied");

    /* R1/R2: armed execute then expiry */
    ek_init(&ek);
    ek_arm(&ek, 0, 100);
    r = ek_execute(&ek, 5, 1);
    CHECK(r.decision == EK_ACCEPT && r.exec_count == 1, "armed execute accepted");
    r = ek_execute(&ek, 101, 2);
    CHECK(r.decision == EK_DENY_EXPIRED, "execute past deadline denied (fail-closed)");
    r = ek_execute(&ek, 102, 3);
    CHECK(r.decision == EK_DENY_EXPIRED, "post-expiry window stays closed");

    /* R3: heartbeat extends; silence expires */
    ek_init(&ek);
    ek_arm(&ek, 0, 100);
    r = ek_heartbeat(&ek, 90, 100);
    CHECK(r.decision == EK_ACCEPT, "heartbeat before deadline extends window");
    r = ek_execute(&ek, 150, 2);
    CHECK(r.decision == EK_ACCEPT, "execute within extended window accepted");
    r = ek_heartbeat(&ek, 260, 100);
    CHECK(r.decision == EK_DENY_EXPIRED, "heartbeat after expiry does not revive");

    /* R4: replay — both immediate and interleaved reuse */
    ek_init(&ek);
    ek_arm(&ek, 0, 1000);
    ek_execute(&ek, 1, 7);
    r = ek_execute(&ek, 2, 7);
    CHECK(r.decision == EK_DENY_REPLAY, "duplicate command id denied");
    r = ek_execute(&ek, 3, 8);
    CHECK(r.decision == EK_ACCEPT, "fresh command id accepted");
    r = ek_execute(&ek, 4, 7);
    CHECK(r.decision == EK_DENY_REPLAY, "interleaved reuse of executed id denied");

    /* R4: hash-bin collision is fail-closed, not permissive */
    ek_init(&ek);
    ek_arm(&ek, 0, 1000);
    ek_execute(&ek, 1, 1);          /* bin 1 */
    r = ek_execute(&ek, 2, 1 + 256);/* bin 1 again -> collision deny */
    CHECK(r.decision == EK_DENY_REPLAY, "replay bin collision denies (fail-closed)");

    /* R5: clock regression */
    ek_init(&ek);
    ek_arm(&ek, 100, 1000);
    r = ek_execute(&ek, 50, 1);
    CHECK(r.decision == EK_DENY_CLOCK, "clock regression denied");

    /* R2: malformed */
    ek_init(&ek);
    ek_arm(&ek, 0, 100);
    r = ek_execute(&ek, 1, 0);
    CHECK(r.decision == EK_DENY_MALFORMED, "zero command id denied");

    /* Boundary: execute exactly at deadline */
    ek_init(&ek);
    ek_arm(&ek, 0, 100);
    r = ek_execute(&ek, 100, 5);
    CHECK(r.decision == EK_DENY_EXPIRED, "execute exactly at deadline denied");

    printf(fails ? "SELFTEST=FAIL fails=%d\n" : "SELFTEST=PASS fails=%d\n", fails);
    return fails ? 1 : 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--selftest") == 0)
        return selftest();

    if (argc == 2 && strcmp(argv[1], "--scenario") == 0) {
        ek_supervisor_t ek;
        ek_init(&ek);
        char line[512];
        int lineno = 0;
        while (fgets(line, sizeof line, stdin)) {
            lineno++;
            if (line[0] == '#' || line[0] == '\n') continue;
            run_scenario_line(&ek, line, lineno);
        }
        return 0;
    }

    fprintf(stderr, "usage: %s --selftest | --scenario < events.jsonl\n", argv[0]);
    return 1;
}
