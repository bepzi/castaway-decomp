#ifndef TARGET_GAME_SIMULATOR_CORE_BOMB_H
#define TARGET_GAME_SIMULATOR_CORE_BOMB_H

extern bool g_bTreeAssert;

// Reports an error in the behaviour tree of an object
#define TREE_REPORT_ERROR(error) \
    g_bTreeAssert = true;        \
    fError = error;              \
    Error(error)

// Reports the error and leaves the function
#define TREE_ERROR_RETURN(error, result) \
    do                                   \
    {                                    \
        TREE_REPORT_ERROR(error);        \
        return result;                   \
    } while (0)

#define TREE_ERROR_RETURN_IF(condition, error, result) \
    do                                                 \
    {                                                  \
        if (condition)                                 \
        {                                              \
            TREE_REPORT_ERROR(error);                  \
            return result;                             \
        }                                              \
    } while (0)

#define TREE_ERROR_IF(condition, error) TREE_ERROR_RETURN_IF(condition, error, kError)
#define TREE_STOP_IF(condition, error) TREE_ERROR_RETURN_IF(condition, error, kNA_StopSim)

#define TREE_SIM_ERROR_IF(treeSim, condition, error) \
    do                                               \
    {                                                \
        if (condition)                               \
        {                                            \
            g_bTreeAssert = true;                    \
            (treeSim).fError = error;                \
            (treeSim).Error(error);                  \
        }                                            \
    } while (0)

#endif
