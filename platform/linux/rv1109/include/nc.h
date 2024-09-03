/**
 * @file nc.h
 * @brief nc模块NC的主要定义和声明
 * @author songjupo 2016-5-23
 */


#ifndef PLATFORM_NC_H
#define PLATFORM_NC_H

#include "coreBaseTypes.h"
#include "osaTask.h"
#include "ulist.h"
#include "ncApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define NC_INSTANCE_ELEMENT_NAME    "$N"
#define NC_INSTANCE_NAME_LEN        (sizeof(NC_INSTANCE_ELEMENT_NAME)/sizeof(char))

#define NC_ELEMENT_NAME_LEN_MAX 64
#define NC_DOT_NAME_LEN_MAX     256
#define NC_VALUE_LEN_MAX        512
#define NC_ATTR_KEY_LEN_MAX     32
#define NC_ATTR_VALUE_LEN_MAX   96
#define NC_ELEMENT_LEN_MAX  (NC_ELEMENT_NAME_LEN_MAX+NC_VALUE_LEN_MAX)

#define NC_ATTR_RETURN_NAME     "return"
#define NC_ATTR_EXEC_NAME       "exec"
#define NC_ATTR_GET_NAME        "get"
#define NC_ATTR_SET_NAME        "set"
#define NC_ATTR_PARAM_NAME      "param"
#define NC_ATTR_INSTANCE_NAME   "instance"
#define NC_ATTR_PREFIX_NAME     "prefix"
#define NC_ATTR_INDEX_NAME      "index"
#define NC_ATTR_LEVEL_NAME      "level"
#define NC_ATTR_ORIGIN_NAME     "origin"


/* NC格式化Element信息的级别，可以选择不同信息进行输出 */
typedef enum
{
    NC_OUTPUT_NORMAL = 1<<0,
    NC_OUTPUT_VALUE  = 1<<1,
    NC_OUTPUT_ATTR   = 1<<2,
}ncOutputLevel_e;

/* NC支持的文件格式 */
typedef enum
{
    NC_FILE_XML = 0,    /* 通用的xml格式 */
    NC_FILE_DOT,        /* 通用的点分法格式 */
    NC_FILE_TXT,        /* 不通用, 文本格式(只有配置nc才需要) */
    NC_FILE_CFG_XML,    /* 不通用, 老的xml配置格式(只适用于从新的配置生成的缩写形式的configNc导出老的xml格式配置文件) */
    NC_FILE_CFG_TXT,    /* 不通用, 老的txt配置格式(只适用于从老的xml格式配置文件生成的nc导出txt格式的配置文件) */
    NC_FILE_CFG_DOT,    /* 通用导出点分格式*/
}ncFileFormat_e;

typedef enum
{
    NC_SRC_BUF = 0,
    NC_SRC_FILE,
    NC_SRC_FD,
}ncDataSource_e;

/* 设置Nc的状态，对于不想再动态创建instance节点的nc在第一次创建成功后将状态置为finished，例如configNc
   其他nc可以保持nc的状态不变，例如phonebookNc
*/
typedef enum
{
    NC_UNINIT = 0,
    NC_INITIALIZING,
    NC_INIT_FINISHED,
}ncState_e;

typedef enum
{
    NC_SUBSTATE_IDLE = 0,
    NC_SUBSTATE_PARSING_DATA,   /* nc正在解析数据(file/fd/buffer等) */
}ncSubstate_e;

typedef enum
{
    NC_PARSE_XML_DOT = 0,   /* 点分法结构的NC, 有instance节点, 例如: root->element1->$N->leaf */
    NC_PARSE_XML_NORMAL,    /* 普通XML的NC, 没有instance的概念, 所有节点都是按XML描述产生 */
}ncXmlParseType_e;


typedef struct
{
    char *key;      /* NC节点attribute名字 */
    char *value;    /* NC节点attribute值 */
}ncElementAttr_t;

typedef enum
{
    NC_SPECIAL_ATTR_NOMAL = 0,
    NC_SPECIAL_ATTR_COMMENTED = 1, //注释掉
}ncElementSpecialAttr_e;

typedef status_t (*ncSetFuncPtr)(char *dotName, char *value);
typedef status_t (*ncGetFuncPtr)(char *dotName, char *buf, int32_t size);
typedef status_t (*ncMapFuncPtr)(char *inputDotName, char *mapDotName, char *realDotName, int32_t size);
typedef status_t (*ncDelFuncPtr)(char *dotName);
typedef int32_t (*ncAddFuncPtr)(char *dotName);
typedef ncElementSpecialAttr_e (*ncGetSpecialAttrFuncPtr)(char *dotName);

typedef struct ncElement_t ncElement_t;

struct ncElement_t
{
    char *name;                 /*节点的名字*/
    char *value;                /*节点信息的存储空间*/
    ulist_t *attrList;          /*节点的属性描述，采用key=value方式描述*/
    ncElement_t *parent;        /*当前节点的父节点，为空表示是根节点*/
    ulist_t *childrenList;      /*当前节点的子节点列表，为空表示是叶子节点*/
    
    ncExecFuncPtr execFunc;     /*rpc的执行函数指针*/
    
    ncSetFuncPtr setFunc;       /*element值设置函数*/
    ncGetFuncPtr getFunc;       /*element值读函数*/
    ncDelFuncPtr delFunc;       /*element的删除函数*/
    ncAddFuncPtr addFunc;       /*element的添加函数*/
    ncGetSpecialAttrFuncPtr getSpecialAttrFunc;       /*element的特殊属性获取函数*/
};


typedef struct
{
    SEM_ID lock;                    /* NC的锁，互斥锁 */
    /* 
      关于NC Name的设计
      ncHandle有一个name, root节点有一个name
      这两个name可以是相同的也可以是不同的
      1: 如果期望可以通过点分法方法处理节点，则两个name必须一致。
      2: 两个name不一致，则无法通过点分法处理节点，只能根据参数中含有ncHandle的接口处理。
    */
    char *name;                     /* 查找NC的唯一标识 */
    
    ncElement_t *root;              /* NC的根节点 */

    ncState_e state;                /* 定义ncHandle的逻辑状态 */
    ncSubstate_e subState;          /* NC的子状态，以便区分某个状态下的不同处理 */
    ncXmlParseType_e xmlParseType;  /* 解析xml文件生成NC的类型, Dot/Normal */
    
    ncOutputLevel_e outputLevel;    /* 输出信息级别，详尽的/只输出name */
    ncElement_t *outputStartElement;/* 输出信息的起始NC节点 */
    
    ncFileFormat_e ioFormat;        /* 输入/输出文件的格式，xml/点分/txt... */
    void *ioHandle;                 /* 输入和输出的读写句柄 */
    ncDataSource_e ioSrcType;       /* NC数据源类型: file/buf/fd */
    FUNCPTR readFunc;               /* 具体的读函数指针 */
    FUNCPTR writeFunc;              /* 具体的写函数指针 */

    /* 以下几个成员只有txt格式NC才会用到，主要是config的处理 */
    FUNCPTR parseFunc;              /* 应用自己解析内容 */
    FUNCPTR parseFinishFunc;        /* 应用解析完成后的必要清理工作 */
    FUNCPTR outputFunc;             /* 应用自己实现输出节点的格式以及内容 */
    void *appData;                  /* 应用在处理nc时需要保留的数据信息 */

    FUNCPTR matchFunc;              /* NC自定义节点名比较函数 */
    FUNCPTR canOutputCheckFunc;     /* NC自定义节点信息是否输出的检查函数 */
    ncMapFuncPtr mapFunc;           /*NC字符串映射函数*/
}ncHandle_t;

/* NC模块错误信息，根据调用任务进行区别保存，多线程下可以正确获得错误码 */
typedef struct
{
    taskId_t caller;
    ncErr_e error;
}ncErrorInfo_t;

/**
 * @brief 创建NC，为NC分配资源并将新创建的NC加入链表中，注意!!!不会创建相同名字的root节点
 * @param name NC名称
 * @return 新的NC指针
 */
ncHandle_t *ncCreate(char *name);

/**
 * @brief 创建NC，为NC分配资源，注意!!!不同于ncCreate，此接口的nc可以随意命名，不限制
 * @param name NC名称
 * @return 新的NC指针
 */
ncHandle_t *ncCreatePrivate(char *name);

/**
 * @brief 销毁NC，释放资源并从NC链表中移除
 * @param nc 需要销毁的NC指针
 * @return 无
 */
void ncDestroy(ncHandle_t *nc);

/**
 * @brief 设置NC的初始化状态，init状态下存在相同节点时自动扩展instance接口，finished状态则是update对应节点value
 * @param ncHandle 需要设置的NC
 * @param newState NC的新状态
 * @return 无
 */
void ncSetInitState(ncHandle_t *ncHandle, ncState_e newState);

/**
 * @brief 获取NC的根节点
 * @param ncHandle 传入的NC指针
 * @return 根节点
 */
ncElement_t *ncGetRootElement(ncHandle_t *ncHandle);

/**
 * @brief nc提供给shell程序使用的调用可执行nc接口
 * @param curElement 要执行的节点
 * @param strArgList shell终端收到的用户输入参数，全都是字符串形式存储
 * @return 函数调用的返回值，注意: 此函数返回字符串是动态分配产生的需要调用者释放
 */
char *ncShellCallApi(ncElement_t *curElement, ulist_t *strArgList);

/**
 * @brief 由名称获取节点指针(不区分大小写)
 * @param ncHandle 传入的NC指针
 * @param dotName 点分法表示的名称
 * @return 节点指针
 */
ncElement_t *ncGetElementByName(ncHandle_t *ncHandle, char *dotName);

/**
 * @brief 由名称获取节点指针
 * @param ncHandle 传入的NC指针
 * @param dotName 点分法表示的名称
 * @param caseFlag 是否区分大小写, Ture区分，False不区分大小写
 * @return 节点指针
 */
ncElement_t *ncGetElementByNameCaseSensitive(ncHandle_t *ncHandle, char *dotName, bool_t caseFlag);


/**
 * @brief 根据点分路径增加节点
 * @param ncHandle 传入的NC指针
 * @param dotName 点分法表示的名称
 * @return 新添加的节点指针
 */
ncElement_t *ncAddElementByName(ncHandle_t *ncHandle, const char *dotName);

/**
 * @brief 根据点分路径查找对应的NC
 * @param name 要查找的nc的名字
 * @return 找到的NC
 */
ncHandle_t *ncFindHandleByName(const char *name);


/**
 * @brief 解析以数组形式保存的nc表示
 * @param nc 存储解析后信息的NC指针 
 * @param buf 需要解析成NC的buf信息
 * @param contentFormat 文件格式
 * @return 成功返回OK，失败返回ERROR
 */
status_t ncParseFromBuf(ncHandle_t *nc, char *buf, ncFileFormat_e contentFormat);

/**
 * @brief 解析从fd中读取的nc表示
 * @param nc 存储解析后信息的NC指针 
 * @param fd 从fd中读取信息
 * @param contentFormat 文件格式
 * @return 成功返回OK，失败返回ERROR
 */
status_t ncParseFromFd(ncHandle_t *nc, int32_t fd, ncFileFormat_e contentFormat);

/**
 * @brief 解析从文件句柄中读取的nc表示
 * @param nc 存储解析后信息的NC指针 
 * @param file 需要解析成NC的file信息
 * @param contentFormat 文件格式
 * @return 成功返回OK，失败返回ERROR
 */
status_t ncParseFromFile(ncHandle_t *nc, char *file, ncFileFormat_e contentFormat);


/**
 * @brief 将NC信息按照不同的格式输出到buffer中，包括从根节点到叶子节点的所有信息
 * @param ncHandle 需要输出信息的NC名
 * @param retBuf 指向保存输出信息存储区的指针
 * @param dstFormat 输出的文件格式
 * @return 成功返回OK，失败返回ERROR
 */
status_t ncOutputToBuf (ncHandle_t *ncHandle,  char **retBuf, ncFileFormat_e dstFormat);

/**
 * @brief 将NC信息按照不同的格式输出到文件中，包括从根节点到叶子节点的所有信息
 * @param ncHandle 需要输出信息的NC名
 * @param path 文件路径
 * @param dstFormat 输出的文件格式
 * @return 成功返回OK，失败返回ERROR
 */
status_t ncOutputToFile(ncHandle_t *ncHandle, char *path, ncFileFormat_e dstFormat);


/**
 * @brief 将NC信息按照不同的格式输出到fd中，包括从根节点到叶子节点的所有信息
 * @param ncHandle 需要输出信息的NC名
 * @param fd 描述符
 * @param dstFormat 输出的文件格式
 * @return 成功返回OK，失败返回ERROR
 */
status_t ncOutputToFd(ncHandle_t *ncHandle, int32_t fd, ncFileFormat_e dstFormat);

/**
* @brief 设置NC出现错误时的错误码
* @param errCode 错误码
*/
void ncSetError(ncErr_e errCode);

/**
 * @brief 根据点分路径增加索引,(顺序添加，如果索引存在就直接返回节点指针)
 * @param name 要添加的nc的名字
 * @return 新添加的节点指针
 */
ncElement_t *ncAddInstance(char *dotName);

/**
 * @brief 根据点分路径增加索引并设置值(顺序添加，如果索引存在就直接设值)
 * @param name 要添加的nc的名字
 * @param value 要设置的参数值
 * @return OK/ERROR
 */
status_t ncSetValueByAddInstance(char *dotName, char *value);

/*
* @brief 获取NC的子状态信息
* @param ncName 要查找的nc名字
* @param 返回nc当前子状态
*/
ncSubstate_e ncGetSubstate(const char *ncName);

/**
 * @brief 给NC加锁
 * @param nc 需要加锁的NC地址
 * @return 无
 */
void ncLock(ncHandle_t *nc);

/**
 * @brief 为NC解锁
 * @param nc 需要解锁的NC地址
 * @return 无
 */
void ncUnlock(ncHandle_t *nc);
#ifdef __cplusplus
}
#endif

#endif

