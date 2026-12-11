/*
 * evidencekit_rt.h — EvidenceKit RT safety supervisor core
 *
 * A deterministic real-time safety supervisor for QNX 8.0 targets.
 * The core state machine has no OS-specific calls, so it compiles both
 * with qcc (QNX 8.0) and any POSIX C compiler (host-side verification).
 *
 * Design rules (all enforced here, testable via fault injection):
 *   R1  No action executes without a prior authorized ARM.
 *   R2  Every armed execution window has a deadline; expiry is fail-closed.
 *   R3  Heartbeats extend the window; silence expires it.
 *   R4  Replay protection: command IDs may execute at most once.
 *   R5  Clock regression: monotonic time only; a shrinking clock is rejected.
 *   R6  All decisions return a receipt (decision + monotonic timestamp).
 *
 * This is NOT certified safety software. It is a hackathon-grade reference
 * implementation for real-time safety-pattern testing.
 */
#ifndef EVIDENCEKIT_RT_H
#define EVIDENCEKIT_RT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define EK_REPLAY_BINS 256u   /* power of two; modular arithmetic is in-range safe */

typedef enum {
    EK_ARMED = 0,     /* window open, actions may execute        */
    EK_EXPIRED,       /* deadline passed, fail-closed            */
    EK_REVOKED        /* explicitly disarmed                     */
} ek_window_state_t;

typedef enum {
    EK_ACCEPT = 0,    /* action authorized and executed          */
    EK_DENY_UNARMED,  /* R1 violated: no open window             */
    EK_DENY_EXPIRED,  /* R2 violated: window expired             */
    EK_DENY_REVOKED,  /* window explicitly revoked               */
    EK_DENY_REPLAY,   /* R4 violated: command ID already used    */
    EK_DENY_CLOCK,    /* R5 violated: monotonicity broken        */
    EK_DENY_MALFORMED /* malformed request                       */
} ek_decision_t;

typedef struct {
    ek_decision_t decision;
    uint64_t       now_ms;      /* monotonic time of decision          */
    uint32_t       cmd_id;      /* command that was evaluated          */
    uint32_t       exec_count;  /* total ACCEPTed commands so far      */
} ek_receipt_t;

/* Supervisor handle: opaque, caller-allocated. */
typedef struct {
    ek_window_state_t window;
    uint64_t deadline_ms;    /* absolute monotonic deadline           */
    uint64_t last_seen_ms;   /* newest timestamp ever observed        */
    uint32_t last_cmd_id;    /* last accepted command                 */
    uint32_t exec_count;
    /*
     * R4 replay protection: bitset of executed command IDs, hashed into
     * EK_REPLAY_BINS bins. A bin collision denies a fresh command ID —
     * fail-closed by design (a rare false denial is safe; a missed replay
     * is not). Bin state survives the whole window; reset clears it.
     */
    uint8_t  executed_bits[EK_REPLAY_BINS / 8u];
} ek_supervisor_t;

/* Initialize a supervisor. */
void ek_init(ek_supervisor_t *ek);

/* Arm (or re-arm) an execution window valid until now_ms + window_ms.
 * Returns the receipt for the ARM itself (decision EK_ACCEPT). */
ek_receipt_t ek_arm(ek_supervisor_t *ek, uint64_t now_ms, uint32_t window_ms);

/* Disarm immediately. Any subsequent action is denied until re-armed. */
ek_receipt_t ek_revoke(ek_supervisor_t *ek, uint64_t now_ms);

/* Heartbeat: extends the current window deadline by window_ms from now_ms.
 * A heartbeat on an expired window does NOT revive it (fail-closed). */
ek_receipt_t ek_heartbeat(ek_supervisor_t *ek, uint64_t now_ms, uint32_t window_ms);

/* Attempt to execute a command. This is the guarded entry point. */
ek_receipt_t ek_execute(ek_supervisor_t *ek, uint64_t now_ms, uint32_t cmd_id);

/* Human-readable decision name (for logs and evidence reports). */
const char *ek_decision_name(ek_decision_t d);

#endif /* EVIDENCEKIT_RT_H */
