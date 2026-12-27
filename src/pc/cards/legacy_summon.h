#ifndef LEGACY_SUMMON_H
#define LEGACY_SUMMON_H

/* Each bit names one of the active duelist's five monster zones.
 * A Set has the same cost as a face-up Normal Summon. */
static inline int Legacy_Cost(int level)
{
    if (level < 1 || level > 12) return -1;
    return (level >= 5) + (level >= 7);
}

static inline int Legacy_Count(unsigned zones)
{
    int count = 0;
    for (; zones; zones &= zones - 1) ++count;
    return count;
}

static inline int Legacy_CanPlay(int level, unsigned occupied)
{
    int cost = Legacy_Cost(level);
    if (cost < 0 || occupied > 31) return 0;
    return cost ? Legacy_Count(occupied) >= cost : occupied != 31;
}

/* No field changes until the last distinct tribute is confirmed. */
enum Legacy_Result { LEGACY_INVALID, LEGACY_MORE, LEGACY_READY };
static inline int Legacy_Select(int level, unsigned occupied, unsigned *chosen, int zone)
{
    unsigned bit;
    if (zone < 0 || zone >= 5 || !Legacy_CanPlay(level, occupied) ||
        (*chosen & ~occupied)) return LEGACY_INVALID;
    bit = 1u << zone;
    if (!Legacy_Cost(level))
        return !*chosen && !(occupied & bit) ? LEGACY_READY : LEGACY_INVALID;
    if (!(occupied & bit) || (*chosen & bit) ||
        Legacy_Count(*chosen) >= Legacy_Cost(level)) return LEGACY_INVALID;
    *chosen |= bit;
    return Legacy_Count(*chosen) == Legacy_Cost(level) ? LEGACY_READY : LEGACY_MORE;
}

/* Prefer the weakest available monsters. For a free summon choose an empty zone. */
static inline int Legacy_Plan(int level, unsigned occupied, const int attack[5], unsigned *chosen)
{
    int i, best, result;
    *chosen = 0;
    if (!Legacy_CanPlay(level, occupied)) return -1;
    do {
        best = -1;
        for (i = 0; i < 5; ++i) {
            unsigned bit = 1u << i;
            if (*chosen & bit) continue;
            if (!!(occupied & bit) != !!Legacy_Cost(level)) continue;
            if (best < 0 || attack[i] < attack[best]) best = i;
        }
        result = Legacy_Select(level, occupied, chosen, best);
    } while (result == LEGACY_MORE);
    return result == LEGACY_READY ? best : -1;
}
#endif
