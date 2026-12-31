# Request from Kurmel Rice Industries (fictional)

**From:** QC desk, Kurmel Rice Industries (fictional), Mahasamund district, Chhattisgarh
**To:** Service team, Tandula Machine Works (fictional), Raipur
**Date:** 9 December 2026
**Subject:** New recipe for our TS-64 (serial TS64-0141) before the firmware 3 upgrade

> Data notice: all data is synthetic and created for Torodo. Kurmel Rice Industries and Tandula Machine Works are made up.

Hello,

We are moving our TS-64 to firmware 3 next week. Our QC desk wrote a recipe for it (`kurmel_draft.trl`), but the sorter's PC says it has errors, and we are not sure it does what we want. Please check it, and send us a fixed recipe and a short note we can understand. We are not programmers.

**What we want the sorter to do, checked in this order:**

1. If the camera could not measure a grain (its width shows as 0.00 mm), reject it as **"unmeasured"**.
2. Reject stones, paddy and husk as **"foreign"**.
3. Reject a grain as **"discoloured"** when r - b is more than 42.
4. Also reject it as **"discoloured"** when r - g is more than 30 (dull, reddish grains).
5. Reject it as **"broken"** when it is shorter than 72% of our whole-grain average, which is 6.9 mm.
6. Reject it as **"chalky"** when chalk is 14% or more.
7. Reject it as **"round"** when its length divided by its width is below 2.4 (bold grains from the neighbouring fields get mixed in).
8. Accept everything else.

On the old firmware we had lanes 12 and 13 switched off because their valves leaked. The valves were replaced in November, so please **do not** skip those lanes any more.

Please keep the recipe name "Kurmel sona v2" so that our daily reports stay the same.

We recorded 3,000 grains on our sorter on 23 November (`data/grains/kurmel.csv`). Please try the recipe on them before you send it back.

Thank you,
QC desk, Kurmel Rice Industries (fictional)
