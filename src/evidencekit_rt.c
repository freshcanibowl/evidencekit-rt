/*
 * evidencekit_rt.c — EvidenceKit RT safety supervisor core
 */
#include "evidencekit_rt.h"
#include <string.h>

void ek_init(ek_supervisor_t *ek)
{
    ek->window      = EK_REVOKED;   /* fail-closed from the start   */
    ek->deadline_ms = 0;
    ek->last_seen_ms = 0;
    ek->last_cmd_id = 0;
    ek->exec_count  = 0;
    memset(ek->executed_bits, 0, sizeof ek->executed_bits);
}

static ek_receipt_t make_receipt(ek_supervisor_t *ek, ek_decision_t d,
                                 uint64_t now_ms, uint32_t cmd_id)
{
    ek_receipt_t r;
    r.decision   = d;
    r.now_ms     = now_ms;
    r.cmd_id     = cmd_id;
    r.exec_count = ek->exec_count;
    return r;
}

static bool clock_regressed(const ek_supervisor_t *ek, uint64_t now_ms)
{
    return now_ms < ek->last_seen_ms;   /* R5: strictly monotonic */
}

ek_receipt_t ek_arm(ek_supervisor_t *ek, uint64_t now_ms, uint32_t window_ms)
{
    if (clock_regressed(ek, now_ms)) {
        ek->window = EK_EXPIRED;        /* broken clock => fail-closed */
        return make_receipt(ek, EK_DENY_CLOCK, now_ms, 0);
    }
    ek->window       = EK_ARMED;
    ek->deadline_ms  = now_ms + (uint64_t)window_ms;
    ek->last_seen_ms = now_ms;
    return make_receipt(ek, EK_ACCEPT, now_ms, 0);
}

ek_receipt_t ek_revoke(ek_supervisor_t *ek, uint64_t now_ms)
{
    if (clock_regressed(ek, now_ms)) {
        ek->window = EK_EXPIRED;
        return make_receipt(ek, EK_DENY_CLOCK, now_ms, 0);
    }
    ek->window       = EK_REVOKED;
    ek->last_seen_ms = now_ms;
    return make_receipt(ek, EK_ACCEPT, now_ms, 0);
}

ek_receipt_t ek_heartbeat(ek_supervisor_t *ek, uint64_t now_ms, uint32_t window_ms)
{
    if (clock_regressed(ek, now_ms)) {
        ek->window = EK_EXPIRED;
        return make_receipt(ek, EK_DENY_CLOCK, now_ms, 0);
    }
    ek->last_seen_ms = now_ms;
    if (ek->window == EK_EXPIRED || ek->window == EK_REVOKED) {
        /* R3/R2: heartbeats cannot revive a dead window (fail-closed). */
        return make_receipt(ek, EK_DENY_EXPIRED, now_ms, 0);
    }
    if (now_ms >= ek->deadline_ms) {
        ek->window = EK_EXPIRED;
        return make_receipt(ek, EK_DENY_EXPIRED, now_ms, 0);
    }
    ek->deadline_ms = now_ms + (uint64_t)window_ms;
    return make_receipt(ek, EK_ACCEPT, now_ms, 0);
}

ek_receipt_t ek_execute(ek_supervisor_t *ek, uint64_t now_ms, uint32_t cmd_id)
{
    if (clock_regressed(ek, now_ms)) {
        ek->window = EK_EXPIRED;
        return make_receipt(ek, EK_DENY_CLOCK, now_ms, cmd_id);
    }
    ek->last_seen_ms = now_ms;

    switch (ek->window) {
    case EK_REVOKED:
        return make_receipt(ek, EK_DENY_REVOKED, now_ms, cmd_id);
    case EK_EXPIRED:
        return make_receipt(ek, EK_DENY_EXPIRED, now_ms, cmd_id);
    case EK_ARMED:
        break;
    }

    if (now_ms >= ek->deadline_ms) {
        ek->window = EK_EXPIRED;        /* R2: deadline lapse is fail-closed */
        return make_receipt(ek, EK_DENY_EXPIRED, now_ms, cmd_id);
    }

    /* R4: replay protection — a command ID may execute once per window.
     * Bitset keyed by cmd_id % EK_REPLAY_BINS: any bin marked as executed
     * denies the command, so collisions fail closed. */
    if (cmd_id == 0) {
        return make_receipt(ek, EK_DENY_MALFORMED, now_ms, cmd_id);
    }
    {
        uint32_t bin = cmd_id % EK_REPLAY_BINS;
        uint8_t mask = (uint8_t)(1u << (bin % 8u));
        if (ek->executed_bits[bin / 8u] & mask) {
            return make_receipt(ek, EK_DENY_REPLAY, now_ms, cmd_id);
        }
        ek->executed_bits[bin / 8u] |= mask;
    }

    ek->last_cmd_id = cmd_id;
    ek->exec_count++;
    return make_receipt(ek, EK_ACCEPT, now_ms, cmd_id);
}

const char *ek_decision_name(ek_decision_t d)
{
    switch (d) {
    case EK_ACCEPT:         return "ACCEPT";
    case EK_DENY_UNARMED:   return "DENY_UNARMED";
    case EK_DENY_EXPIRED:   return "DENY_EXPIRED";
    case EK_DENY_REVOKED:   return "DENY_REVOKED";
    case EK_DENY_REPLAY:    return "DENY_REPLAY";
    case EK_DENY_CLOCK:     return "DENY_CLOCK";
    case EK_DENY_MALFORMED: return "DENY_MALFORMED";
    }
    return "UNKNOWN";
}
