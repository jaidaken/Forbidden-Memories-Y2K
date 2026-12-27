# Forbidden Memories Y2K gameplay preview

The `official-rules` branch changes PC duels. Use a separate save for testing.
Build from source with your own US disc image as described in the README.
Upstream releases do not include these changes.

## Trying the first milestone

- Pick a monster and choose face-up to Summon or face-down to Set.
- For Levels 1–4, confirm an empty monster zone. For Levels 5–6, confirm one of your monsters. For Levels 7–12, confirm two different monsters. The last Tribute’s zone becomes the destination.
- For two Tributes, listen for the selection sound after the first pick. There is no visual marker yet. Cancel during placement to abandon the selection before the final confirmation. Cancel from the hand to skip playing a card and proceed to field actions.
- The CPU tries its chosen card, then scans its hand for an alternative. It prefers the lowest modified ATK for Tributes and passes if it cannot place a card.

## Scope and risks

This is a Level-based prototype. The original game’s card classifications and Levels still apply. Special Summon restrictions, exceptions, separate Graveyard tracking, and card-specific Tribute effects are pending. The original hand limit, battle system, Guardian Stars and one-play turn structure remain. Multi-card combinations from hand are disabled to prevent bypassing costs. This can make the original campaign harder. The CPU no longer uses its scripted multi-card combinations or pulls substitutes from the deck. Avoid saving or restoring mid-selection.

## Verification

From the repository root run

```sh
cc -std=c11 -Wall -Wextra -Werror -Isrc tests/pc/legacy_summon_test.c -o legacy-test
./legacy-test
```

The tests cover the cost and destination matrix and exercise the controller adapter with simulated records. They do not drive the display or input loop. Before release, check both sides in a live duel, including a full row, cancellation after one Tribute, Set position, passing with five unplayable cards, and returning to the hand on the following turn. Validate campaign progression before treating this branch as a replacement for upstream.
