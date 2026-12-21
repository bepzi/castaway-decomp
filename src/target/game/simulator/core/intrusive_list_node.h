#ifndef TARGET_GAME_SIMULATOR_CORE_INTRUSIVE_LIST_NODE_H
#define TARGET_GAME_SIMULATOR_CORE_INTRUSIVE_LIST_NODE_H

struct intrusive_list_node
{
    intrusive_list_node* mpNext;
    intrusive_list_node* mpPrev;
};

#endif
