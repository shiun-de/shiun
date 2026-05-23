# campaign/

Crowdfunding-facing copy for Shiun. This directory is the source of truth for everything a backer, journalist, or campaign collaborator reads before they reach the technical files.

## What's here

- [`report.md`](report.md) — the full first-development completion report. The canonical written artifact: thesis, market, product, status, architecture, validation, BOM, roadmap, ask, risks, bottom line. Backers who go deep read this.
- [`pitch.md`](pitch.md) — the short version. 600–900 words. Marketing-grade copy for the campaign page and press inquiries.
- [`faq.md`](faq.md) — 15 questions a backer would actually ask, each answered in 2–4 sentences with concrete numbers.

## Who this is for

- **Campaign team** — primary owner. Pulls copy directly from these files into the platform (Kickstarter / Indiegogo / direct).
- **Backers** — the report is linked from the pitch; the FAQ is linked from both.
- **Press** — the pitch is the press-friendly summary; the report is the technical-due-diligence document.

## How to keep this in sync with engineering truth

When bench measurements or prototype status change, propagate in this order:

1. Update [`report.md`](report.md) first. It is the canonical document and the source of every number.
2. Reflect the change in [`pitch.md`](pitch.md) if the change touches one of the four headline behaviors (dark / calibration / adaptive / battery).
3. Update [`faq.md`](faq.md) for any question whose answer cites a specific number from the report.
4. Cross-check that any reference into the codebase ([`../firmware/`](../firmware/), [`../hardware/BOM.md`](../hardware/BOM.md), [`../enclosure/macros/`](../enclosure/macros/), [`../docs/power-budget.md`](../docs/power-budget.md)) still resolves.

The report is the upstream document. The pitch and the FAQ are downstream of it. Don't edit a number in the FAQ without updating the report first — a backer who notices the contradiction notices a credibility problem.

## Conventions

- Markdown only. No HTML, no platform-specific embeds — that work happens when copy is moved to the campaign platform.
- Numbers are either specific (with units) or explicitly marked `(prototype)` to flag a measurement the campaign team should drop in before publishing.
- No emojis. At most one exclamation mark in the whole directory.
- Relative repo paths (`../firmware/`, `../hardware/BOM.md`) so a backer browsing the source can click through.
