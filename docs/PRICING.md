# Pricing terms for check_proof

These are terms only. No service is deployed and nothing is charged.
Local offline replay stays available and free.

## Terms

- Operation: check_proof
- Unit: one check of one proposed proof against one pinned claim
- Amount: 20000
- Decimals: 6
- Currency: USDC
- Network: eip155:8453
- Asset: 0x833589fCD6eDb6E08f4c7C32D4f71b54bdA02913
- Billable verdicts: PROVED, REFUTED, OPEN, UNSUPPORTED, INVALID
- Free: pre-entry refusal, ERROR
- Status: not deployed
- Server: none
- Sponsor: https://github.com/sponsors/MavenRain

## What the terms mean

- The amount is in USDC base units. 20000 base units at 6 decimals
  is USD 0.02.
- Network `eip155:8453` is Base mainnet. The asset is the USDC
  contract on Base mainnet.
- One unit is one check of one proposed proof against one pinned
  claim. Each check gives one verdict.
- A check that gives PROVED, REFUTED, OPEN, UNSUPPORTED or INVALID is
  billable.
- A pre-entry refusal and ERROR are free. A pre-entry refusal is a
  request that is refused before the check starts.
- A retry with the same request id is charged once.
- An unwanted verdict gets no refund.
- Payment never changes a verdict.
- The recipient is set at deployment. These terms name no recipient.
- There is no server URL. No HTTP 402 response exists before a
  deployment.

The same terms are in [llms.txt](../llms.txt) and in the `x-pricing`
member of [openapi.json](../openapi.json). The local `check_proof`
tool is described in the [agent guide](AGENT.md).

## Sponsorship

Human sponsorship stays primary. GitHub Sponsors is the only channel:
https://github.com/sponsors/MavenRain. See
[FUNDING.yml](../.github/FUNDING.yml), [funding.json](../funding.json)
and [ai-donate.json](../.well-known/ai-donate.json).

## Not approved

Each of these needs its own approval: a registry entry, a deployment,
payment configuration, any charge or live test, a campaign or escrow,
and traffic or cost data. The S13 gate is not part of `make check`.
