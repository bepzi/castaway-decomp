#ifndef TARGET_GAME_LEVEL_TREE_INSTANCE_ENUMS_H
#define TARGET_GAME_LEVEL_TREE_INSTANCE_ENUMS_H

namespace WindTree
{
    enum eBranchStyle
    {
        kPalmBranch = 0,
        kDateBranch = 1,
        kBananaBranch = 2,
        kPapayaBranch = 3,

        kTotalBranchStyles
    };
} // namespace WindTree

namespace WindTree
{
    enum eTreeType
    {
        kPalmTree = 0,
        kDateTree = 1,
        kBananaTree = 2,
        kPapayaTree = 3,
        kTotalTreeTypes = 4,
        kErrorTree = 4
    };
} // namespace WindTree

#endif
