/**
 * @file ulist.h
 * @brief 声明ulist的所有接口。
 *
 * ulist(utils list)是一个单向链表，节点称为node，记录了用户交由链表管理的数据
 * 目前支持的功能有初始化链表、释放链表、添加节点、删除节点、获取节点等功能.
 *
 * @author 宋聚坡 2015年4月21日
 */

#ifndef __ULIST_H__
#define __ULIST_H__


#include "osaSem.h"


#ifdef __cplusplus
extern "C"
{
#endif

typedef addr_t (*uListSpecificFreeFuncPtr)(addr_t);
typedef int32_t (*uListElementCompareFuncPtr)(addr_t, addr_t);

/**
* @brief Structure for referencing a node in a utils list.
**/
typedef struct unode unode_t;

struct unode
{
    /**
     * @brief pointer to next node in the list 
     */
    unode_t *next;
    /**
     * @brief data/struct's pointer that managed by list 
     */
    addr_t element;          
};

/**
* @brief Structure for referencing a list of elements.
**/
typedef struct
{
    /**
     * @brief semaphor that guarantee atom operation of list
     */
    SEM_ID lockSem; 
    /** 
     * @brief total number of list's node 
     */
    int32_t size;   
    /**
     * @brief basic element of list 
     */
    unode_t *node;          
}ulist_t;


/**
 * @brief 创建一个ulist_t对象并做初始化工作.
 * @param withLock 是否为新的链表创建保护锁机制, 0 表示不启用，调用者自己考虑.
 * @return 返回创建好的ulist_t指针.
 */
ulist_t *uListInit(bool_t withLock);

/**
 * @brief 释放一个ulist_t对象.
 * @param list 将要释放的ulist_t对象指针.
 * @return OK/ERROR 成功释放/释放失败，存在未释放的node,需要调用者去释放链表里的结点空间.
 */
status_t uListUninit(ulist_t *list);


/**
 * @brief 获取list中记录的结点个数.
 * @param list 要获取结点个数的ulist_t对象指针.
 * @return 结点个数.
 */
int32_t uListSize(ulist_t *list);

/**
 * @brief 检查结点索引是否是list的最后一个.
 * @param list 要检查节点索引的ulist_t对象指针.
 * @param pos 节点的索引值，从0开始.
 * @return 0/1 不是最后一个/是最后一个.
 */
bool_t uListEol(ulist_t *list, int32_t pos);

/**
 * @brief 在list的指定位置添加记录用户数据的结点.
 * @param list 记录用户数据的ulist_t对象指针.
 * @param element 用户数据首地址.
 * @param pos 插入节点的位置. 从0开始.
 * @return 返回list的节点总个数.
 */
int32_t uListAdd(ulist_t *list, addr_t element, int32_t pos);

/**
 * @brief 删除list中的指定节点.注意!!! 此接口并不是放用户数据，需要调用者释放.
 * @param list 记录用户数据的ulist_t对象指针.
 * @param pos 将要删除的节点位置. 从0开始.
 * @return 用户数据首地址.
 */
addr_t uListRemove(ulist_t *list, int32_t pos);

/**
 * @brief 删除list中的指定节点,并调用用户传递的释放接口freeFunc释放用户数据.
 * @param list 记录用户数据的ulist_t对象指针.
 * @param pos 将要删除的节点位置. 从0开始.
 * @param freeFunc 释放用户数据的接口函数指针,要求可以完全释放用户数据.
 * @return 返回剩余结点的个数.
 */
int32_t uListRemoveAndFree(ulist_t *list, int32_t pos, addr_t (*freeFunc)(addr_t));

/**
 * @brief 释放list中所有结点和结点记录的用户数据，需要调用者提供的specificFree函数能够有效释放用户数据.
 * @param list 要彻底释放的ulist_t对象指针.
 * @param specificFree 释放用户数据的接口函数指针，要求可以释放用户数据.
 * @return 无.
 */
void uListSpecialClear(ulist_t *list, uListSpecificFreeFuncPtr freeFunc);

/**
 * @brief 在list的末尾添加记录用户数据的结点.
 * @param list 记录用户数据的ulist_t对象指针.
 * @param element 用户数据首地址.
 * @return 返回list的节点总个数.
 */
int32_t uListAppend(ulist_t *list, addr_t element);

/**
 * @brief 获取指定位置上的节点.
 * @param list 记录用户数据的ulist_t对象指针.
 * @param pos 要获取的节点位置. 从0开始.
 * @return 返回用户数据的地址.
 */
addr_t uListGet(ulist_t *list, int32_t pos);

/**
 * @brief 获取指定节点的位置.
 * @param list 记录用户数据的ulist_t对象指针.
 * @param element 要获取的节点.
 * @return 返回用户数据的地址.
 */
int32_t uListPosGetByElement(ulist_t *list, addr_t element);

/**
 * @brief 获取list上的第一个节点.
 * @param list 记录用户数据的ulist_t对象指针.
 * @return 返回第一个用户数据的地址.
 */
addr_t uListFirst(ulist_t *list);

int32_t uListSearch(ulist_t *list, addr_t element, uListElementCompareFuncPtr compareFunc);


/**
 * @brief 比较两个ulist_t链表是否相等
 *        链表相等的定义是它们包含相同数量的元素，并且对应位置上的元素通过compareFunc比较结果为TRUE
 *        如果两个链表都是NULL，也认为他们是相等的
 * @param list1 第一个要比较的ulist_t对象指针
 * @param list2 第二个要比较的ulist_t对象指针
 * @param compareFunc 比较两个元素是否相等的回调函数，如果传NULL，则使用默认比较函数strcmp
 * @return bool_t 如果两个链表相等返回TRUE，否则返回FALSE
 */
bool_t uListEqual(ulist_t *list1, ulist_t *list2, uListElementCompareFuncPtr compareFunc);
/**
 * @brief 清空节点不需要释放(free)的链表.
 * @param list 需要清空的链表.
 * @return 无.
 */
void uListClearWithNodeNoNeedFree(ulist_t *list);

#ifdef __cplusplus
}
#endif

#endif

