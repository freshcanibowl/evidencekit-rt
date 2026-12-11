# EvidenceKit RT — Market Research & Monetization Plan
*Method: replica-entrepreneur. Sample size honesty: QNX is a niche B2B ecosystem —
public review volume is small. Sources used: Hacker News Algolia API (public, within
terms), official QNX codelabs/issues repo, Devpost hackathon rules. Reddit blocked
by anti-bot wall this session — noted, not fabricated. No invented quotes anywhere.*

## 1. What the ecosystem "hates" (evidence-backed)

| Pain | Evidence | Sources |
|---|---|---|
| Getting a QNX environment running is the #1 friction | QNX's own codelabs dedicate 3 of 21 tutorials just to license + QSTI/QEMU setup (get-non-commercial-qnx-license, setup-qsti-qemu-on-ubuntu, qsti-qemu-on-wsl); HN "Ask HN: How to obtain a QNX non-commercial license?" exists precisely because it's hard | QNX codelabs repo, HN Algolia |
| Historically closed, proprietary tooling; recent open pivot | QNX Everywhere (2026) opened non-commercial licenses, open aports repo, public codelabs — a deliberate response to developer complaints about closedness | qnx.github.io, qnx-ports/aports |
| No mainstream fault-injection/evidence tooling for RTOS safety logic | HN fault-injection hits are all about hardware/security attacks (laser, EMFI, SGX) or JVM (Byte-Monkey, 77 pts); nothing targets real-time safety supervisors on RTOS targets | HN Algolia: "fault injection" |
| AI-assisted QNX dev is brand new | QNX published qnx-agent-skills (Sept 2026) because agents "know little that is specific to QNX and fall back on Linux assumptions" | qnx/codelabs qnx-agent-skills.md |

**Thin themes flagged:** Reddit r/QNX unreadable this session; no App-Store-style
review corpus exists for this category. Themes 1–2 rest on QNX's own documentation
choices (revealed preference), theme 3 on absence-in-search, theme 4 on QNX's own
framing. None is backed by 100+ reviews — this is a B2B niche.

## 2. What is missing (named gaps)

1. **A reproducible safety-evidence gate** — nothing in the QNX ecosystem lets a
   developer hand a judge/reviewer a one-command, replayable proof their watchdog/
   authorization logic fails closed. (Our `scripts/build_and_verify.sh`.)
2. **Scenario-as-data fault injection** — existing RTOS testing is code-written;
   JSONL scenarios make failures reviewable by non-authors.
3. **Agent-readable QNX safety knowledge** — qnx-agent-skills covers porting, not
   safety-pattern testing. An evidence-harness skill is an open lane.

## 3. Positioning (three options, one recommended)

**A. (recommended) "The evidence layer for QNX real-time safety."**
> For embedded teams who must *prove* their real-time safety logic survives
> faults — not just demonstrate a happy path — EvidenceKit RT turns safety
> rules into replayable, judge-verifiable evidence receipts.

**B. "Byte-Monkey for RTOS"** — catchy but narrower; HN precedent shows the
framing works (77 pts for JVM fault injection), yet RTOS buyers care about
evidence/compliance, not chaos fun.

**C. "CI for QNX supervisors"** — strongest long-term product, weakest
hackathon story.

## 4. Monetization plan (post-hackathon)

| Tier | What | Price | Why it converts |
|---|---|---|---|
| OSS core (MIT, now) | C core, runner, scenarios, gate | free | credibility + QNX ecosystem goodwill; hackathon visibility |
| EvidenceKit RT Pro | HTML evidence reports, PDF sign-off packs, N scenario libraries per industry (medical device, automotive, industrial) | $49–199/mo per team | compliance-evidence workflows have budget; buyers are QA/safety leads |
| QNX Agent Skill Pack | skills that let Claude/Codex write scenarios, run QEMU, and audit receipts against R1–R6 | $99 one-time + updates | rides the official qnx-agent-skills wave; QNX itself legitimized agent-driven QNX dev |
| Services | fixed-fee "evidence pack for your supervisor" engagements | RM 5k–15k | direct monetization of what we just demoed; PAIR/CARLi/CaniBowl scenarios become portfolio |

The hackathon submission is the marketing asset: the honest evidence matrix is
the differentiator no incumbent marketing can fake.

## 5. Next actions

1. Submit EvidenceKit RT to Devpost (Developer Tooling & Host Tools) — deadline Dec 16 03:00 MYT.
2. After submission: extract the harness into PAIR Guardian RT (Robotics & Medical
   scenarios) as the second entry if time permits.
3. Ship the Pro-tier HTML report generator (1–2 days of work) as the first
   monetizable increment.
