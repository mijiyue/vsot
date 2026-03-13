#include <sys/socket.h>
#include <stdio.h>
#include "onvifApi.h"
#include "soapStub.h"
#include "logApi.h"
#include "vSotBaseDefs.h"

/* ONVIF-MEM: 全文件内存/资源标注见 ../MEMORY_ANNOTATION.zh-CN.md（Header 已 soap_strdup；事件体为 soap_malloc） */

#define ONVIF_ClIENT_UUID_LEN    (128)

STATIC char *onvifClientlogName = "onvif.client";
typedef struct
{
    int status;
    int sendTimerId;
}onvifClientBaseEventInfo_t;

STATIC onvifClientBaseEventInfo_t gOnvifClientEventStatus;

/* ONVIF-MEM: 本函数内均为 soap_malloc，由调用方 soap_destroy+soap_end 回收（见 MEMORY_ANNOTATION.zh-CN.md） */
STATIC int onvifClientBaseEventInfoSet(struct soap *soap,struct _wsnt__Notify *notify, int on ,int operation)
{
    int size = 0;
    struct wsnt__NotificationMessageHolderType *tempPtr = NULL;
    struct tt__ItemList *sourcePtr = NULL;

    notify->__sizeNotificationMessage = 1;
    size = notify->__sizeNotificationMessage;
    notify->NotificationMessage_ = (struct wsnt__NotificationMessageHolderType *)soap_malloc(soap, sizeof(struct wsnt__NotificationMessageHolderType)*size);
    tempPtr = notify->NotificationMessage_ ;
    if(tempPtr)
    {
            memset(tempPtr, 0, sizeof(struct wsnt__NotificationMessageHolderType));
            tempPtr->SubscriptionReference = (struct wsa5__EndpointReferenceType *)soap_malloc(soap, sizeof(struct wsa5__EndpointReferenceType));         
            if(tempPtr->SubscriptionReference)
            {
                tempPtr->SubscriptionReference->Address = (char *) soap_malloc(soap, sizeof(char) *128);
                if (tempPtr->SubscriptionReference->Address)
                {
                    uStrSafeCopy(tempPtr->SubscriptionReference->Address, 128, onvifServerGetClientAddr());
                }
                tempPtr->SubscriptionReference->Metadata = NULL;
                tempPtr->SubscriptionReference->ReferenceParameters = NULL;
                tempPtr->SubscriptionReference->__any = NULL;
                tempPtr->SubscriptionReference->__anyAttribute = NULL;
            }
                
            tempPtr->Topic = (struct wsnt__TopicExpressionType *)soap_malloc(soap, sizeof(struct wsnt__TopicExpressionType));
            if(tempPtr->Topic)
            {
                tempPtr->Topic->Dialect = (char *)soap_malloc(soap, sizeof(char) *128);
                if (tempPtr->Topic->Dialect)
                {
                    uStrSafeCopy(tempPtr->Topic->Dialect, 128, "http://www.onvif.org/ver10/tet/topicExpression/ConcreteSet");
                }
    
                tempPtr->Topic->__mixed = (char *)soap_malloc(soap, sizeof(char) *128);
                if (tempPtr->Topic->__mixed)
                {
                    uStrSafeCopy(tempPtr->Topic->__mixed, 128, "tns1:RuleEngine/CellMotionDetector/Motion");
                }
            }

            {
                tempPtr->Message.tt__Message = (struct _tt__Message *)soap_malloc(soap, sizeof(struct _tt__Message));
                if(tempPtr->Message.tt__Message)
                {
                    
                    tempPtr->Message.tt__Message->PropertyOperation = (enum tt__PropertyOperation *)soap_malloc(soap, sizeof(enum tt__PropertyOperation));
                    if (tempPtr->Message.tt__Message->PropertyOperation)
                    {
                        *(tempPtr->Message.tt__Message->PropertyOperation) = operation;
                    }
                    tempPtr->Message.tt__Message->UtcTime = time(NULL);
    
                    tempPtr->Message.tt__Message->Source = (struct tt__ItemList *)soap_malloc(soap, sizeof(struct tt__ItemList) * 3);
                    sourcePtr = tempPtr->Message.tt__Message->Source;
                    if(tempPtr->Message.tt__Message->Source)
                    {    
                        tempPtr->Message.tt__Message->Source->SimpleItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem));
                        if (tempPtr->Message.tt__Message->Source->SimpleItem)
                        {
                            tempPtr->Message.tt__Message->Source->SimpleItem->Name = (char *) soap_malloc(soap, sizeof(char) *128);  
                            if (tempPtr->Message.tt__Message->Source->SimpleItem->Name)
                            {            
                                uStrSafeCopy(tempPtr->Message.tt__Message->Source->SimpleItem->Name, 128, "VideoSourceConfigurationToken");
                            }

                            tempPtr->Message.tt__Message->Source->SimpleItem->Value = (char *) soap_malloc(soap, sizeof(char) *128);  
                            if (tempPtr->Message.tt__Message->Source->SimpleItem->Value)   
                            {       
                                uStrSafeCopy(tempPtr->Message.tt__Message->Source->SimpleItem->Value, 128, "VideoSourceToken");
                            }
                        }

                        sourcePtr ++;
                        if(sourcePtr)
                        {
                            sourcePtr->SimpleItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem));
                            sourcePtr->SimpleItem->Name = (char *) soap_malloc(soap, sizeof(char) *128); 
                            if (sourcePtr->SimpleItem->Name)
                            {                           
                                uStrSafeCopy(sourcePtr->SimpleItem->Name, 128, "VideoAnalyticsConfigurationToken");
                            }
                            
                            sourcePtr->SimpleItem->Value = (char *) soap_malloc(soap, sizeof(char) *128);
                            if (sourcePtr->SimpleItem->Value)
                            {
                                uStrSafeCopy(sourcePtr->SimpleItem->Value, 128, "VideoAnalyticsToken");
                            }
                        }
                        sourcePtr ++;
                        if(sourcePtr)
                        {
                            sourcePtr->SimpleItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem));
                            if (sourcePtr->SimpleItem)
                            {
                                sourcePtr->SimpleItem->Name = (char *) soap_malloc(soap, sizeof(char) *128);
                                if (sourcePtr->SimpleItem->Name)
                                {
                                    uStrSafeCopy(sourcePtr->SimpleItem->Name, 128, "Rule");
                                }
                                
                                sourcePtr->SimpleItem->Value = (char *) soap_malloc(soap, sizeof(char) *128);
                                if (sourcePtr->SimpleItem->Value)
                                {
                                    uStrSafeCopy(sourcePtr->SimpleItem->Value, 128, "MyMotionDetectorRule");
                                }
                            }
                        }
                
                    }

                    tempPtr->Message.tt__Message->Data = (struct tt__ItemList *)soap_malloc(soap, sizeof(struct tt__ItemList));
                    if(tempPtr->Message.tt__Message->Data)
                    {    
                        tempPtr->Message.tt__Message->Data->SimpleItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem));
                        if (tempPtr->Message.tt__Message->Data->SimpleItem)
                        {
                            tempPtr->Message.tt__Message->Data->SimpleItem->Name = (char *) soap_malloc(soap, sizeof(char) *128);
                            if (tempPtr->Message.tt__Message->Data->SimpleItem->Name)
                            {
                                uStrSafeCopy(tempPtr->Message.tt__Message->Data->SimpleItem->Name, 128, "IsMotion");
                            }
                            
                            tempPtr->Message.tt__Message->Data->SimpleItem->Value = (char *) soap_malloc(soap, sizeof(char) *128);
                            if(on == 1)
                            {
                                uStrSafeCopy(tempPtr->Message.tt__Message->Data->SimpleItem->Value, 128, "true");
                            }
                            else
                            {
                                uStrSafeCopy(tempPtr->Message.tt__Message->Data->SimpleItem->Value, 128, "false");
                            }
                        }
                    }

                }
            }
        }

    return OK;

    /* ONVIF-MEM: 以下为注释死代码；若启用，uStrGetCopy 与 soap_malloc 混用会泄漏/悬空，勿直接打开。 */
    /* 暂时支持一个事件上报
    tempPtr++;
    if (tempPtr)
    {
        memset(tempPtr, 0, sizeof(struct wsnt__NotificationMessageHolderType));
        tempPtr->SubscriptionReference = (struct wsa5__EndpointReferenceType *)soap_malloc(soap, sizeof(struct wsa5__EndpointReferenceType));         
        if(tempPtr->SubscriptionReference)
        {
            tempPtr->SubscriptionReference->Address = (char *) soap_malloc(soap, sizeof(char) *128);
            tempPtr->SubscriptionReference->Address = uStrGetCopy(onvifServerGetClientAddr());
            tempPtr->SubscriptionReference->Metadata = NULL;
            tempPtr->SubscriptionReference->ReferenceParameters = NULL;
            tempPtr->SubscriptionReference->__any = NULL;
            tempPtr->SubscriptionReference->__anyAttribute = NULL;
        }

        tempPtr->Topic = (struct wsnt__TopicExpressionType *)soap_malloc(soap, sizeof(struct wsnt__TopicExpressionType));
        if(tempPtr->Topic)
        {
            tempPtr->Topic->Dialect = (char *)soap_malloc(soap, sizeof(char) *128);

            tempPtr->Topic->Dialect=uStrGetCopy("http://www.onvif.org/ver10/tet/topicExpression/ConcreteSet");

            tempPtr->Topic->__mixed = (char *)soap_malloc(soap, sizeof(char) *128);
            tempPtr->Topic->__mixed = uStrGetCopy("tns1:VideoSource/MotionAlarm");
        }

        tempPtr->ProducerReference = (struct wsa5__EndpointReferenceType *)soap_malloc(soap, sizeof(struct wsa5__EndpointReferenceType));
        if(tempPtr->ProducerReference)
        {
            tempPtr->ProducerReference->Address = (char *) soap_malloc(soap, sizeof(char) *128);
            tempPtr->ProducerReference->Address = uStrGetCopy("http://172.16.12.180:8181/Subscription?Index=0");
            tempPtr->ProducerReference->ReferenceParameters = NULL;
            tempPtr->ProducerReference->Metadata = NULL;
            tempPtr->ProducerReference->__any = NULL;
            tempPtr->ProducerReference->__anyAttribute = NULL;
        }

        {
            tempPtr->Message.tt__Message = (struct _tt__Message *)soap_malloc(soap, sizeof(struct _tt__Message));
            if(tempPtr->Message.tt__Message)
            {
                
                //tempPtr->Message.tt__Message->PropertyOperation = Changed;
                tempPtr->Message.tt__Message->PropertyOperation = (enum tt__PropertyOperation *)soap_malloc(soap, sizeof(enum tt__PropertyOperation));
                if (tempPtr->Message.tt__Message->PropertyOperation)
                {
                    *(tempPtr->Message.tt__Message->PropertyOperation) = on;
                }
                tempPtr->Message.tt__Message->UtcTime = time(NULL);
                tempPtr->Message.tt__Message->Data = (struct tt__ItemList *)soap_malloc(soap, sizeof(struct tt__ItemList));
                if(tempPtr->Message.tt__Message->Data)
                {
                    //tempPtr->Message.tt__Message->Data->ElementItem = (struct _tt__ItemList_ElementItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_ElementItem));
                    //tempPtr->Message.tt__Message->Data->ElementItem->Name = (char *) soap_malloc(soap, sizeof(char) *128);                    
                    //tempPtr->Message.tt__Message->Data->ElementItem->Name = uStrGetCopy("Motion");
                    //tempPtr->Message.tt__Message->Data->ElementItem = NULL;

                    tempPtr->Message.tt__Message->Data->SimpleItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem));
                    tempPtr->Message.tt__Message->Data->SimpleItem->Name = (char *) soap_malloc(soap, sizeof(char) *128);
                    tempPtr->Message.tt__Message->Data->SimpleItem->Name = uStrGetCopy("State");

                    tempPtr->Message.tt__Message->Data->SimpleItem->Value = (char *) soap_malloc(soap, sizeof(char) *128);
                    if(on)
                    {
                        tempPtr->Message.tt__Message->Data->SimpleItem->Value = uStrGetCopy("true");
                    }
                    else
                    {
                        tempPtr->Message.tt__Message->Data->SimpleItem->Value = uStrGetCopy("false");
                    }
                }

                tempPtr->Message.tt__Message->Source = (struct tt__ItemList *)soap_malloc(soap, sizeof(struct tt__ItemList));
                if(tempPtr->Message.tt__Message->Source)
                {
                    //tempPtr->Message.tt__Message->Source->ElementItem = (struct _tt__ItemList_ElementItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_ElementItem));
                    //tempPtr->Message.tt__Message->Source->ElementItem->Name = (char *) soap_malloc(soap, sizeof(char) *128);
                    //tempPtr->Message.tt__Message->Source->ElementItem->Name = uStrGetCopy("Motion");
                    //tempPtr->Message.tt__Message->Source->ElementItem->Name =NULL;

                    tempPtr->Message.tt__Message->Source->SimpleItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem));
                    tempPtr->Message.tt__Message->Source->SimpleItem->Name = (char *) soap_malloc(soap, sizeof(char) *128);
                    tempPtr->Message.tt__Message->Source->SimpleItem->Name = uStrGetCopy("Source");

                    tempPtr->Message.tt__Message->Source->SimpleItem->Value = (char *) soap_malloc(soap, sizeof(char) *128);
                    tempPtr->Message.tt__Message->Source->SimpleItem->Value = uStrGetCopy("VideoSource_1");
                }
            }
        }
    }

    tempPtr++;
    if (tempPtr)
    {
        memset(tempPtr, 0, sizeof(struct wsnt__NotificationMessageHolderType));
        tempPtr->SubscriptionReference = (struct wsa5__EndpointReferenceType *)soap_malloc(soap, sizeof(struct wsa5__EndpointReferenceType));         
        if(tempPtr->SubscriptionReference)
        {
            tempPtr->SubscriptionReference->Address = (char *) soap_malloc(soap, sizeof(char) *128);
            tempPtr->SubscriptionReference->Address = uStrGetCopy(onvifServerGetClientAddr());
            tempPtr->SubscriptionReference->Metadata = NULL;
            tempPtr->SubscriptionReference->ReferenceParameters = NULL;
            tempPtr->SubscriptionReference->__any = NULL;
            tempPtr->SubscriptionReference->__anyAttribute = NULL;
        }
            
        tempPtr->Topic = (struct wsnt__TopicExpressionType *)soap_malloc(soap, sizeof(struct wsnt__TopicExpressionType));
        if(tempPtr->Topic)
        {
            tempPtr->Topic->Dialect = (char *)soap_malloc(soap, sizeof(char) *128);

            tempPtr->Topic->Dialect=uStrGetCopy("http://www.onvif.org/ver10/tet/topicExpression/ConcreteSet");

            tempPtr->Topic->__mixed = (char *)soap_malloc(soap, sizeof(char) *128);
            tempPtr->Topic->__mixed = uStrGetCopy("tns1:VideoSource/MotionAlarm");
        }
        
        tempPtr->ProducerReference = (struct wsa5__EndpointReferenceType *)soap_malloc(soap, sizeof(struct wsa5__EndpointReferenceType));
        if(tempPtr->ProducerReference)
        {
            tempPtr->ProducerReference->Address = (char *) soap_malloc(soap, sizeof(char) *128);
            tempPtr->ProducerReference->Address = uStrGetCopy("http://172.16.12.180:8181/Subscription?Index=0");
            tempPtr->ProducerReference->ReferenceParameters = NULL;
            tempPtr->ProducerReference->Metadata = NULL;
            tempPtr->ProducerReference->__any = NULL;
            tempPtr->ProducerReference->__anyAttribute = NULL;
        }
        
        {
            tempPtr->Message.tt__Message = (struct _tt__Message *)soap_malloc(soap, sizeof(struct _tt__Message));
            if(tempPtr->Message.tt__Message)
            {
                
                tempPtr->Message.tt__Message->PropertyOperation = (enum tt__PropertyOperation *)soap_malloc(soap, sizeof(enum tt__PropertyOperation));
                if (tempPtr->Message.tt__Message->PropertyOperation)
                {
                    *(tempPtr->Message.tt__Message->PropertyOperation) = on;
                }
                tempPtr->Message.tt__Message->UtcTime = time(NULL);
                tempPtr->Message.tt__Message->Data = (struct tt__ItemList *)soap_malloc(soap, sizeof(struct tt__ItemList));
                if(tempPtr->Message.tt__Message->Data)
                {
                    //tempPtr->Message.tt__Message->Data->ElementItem = (struct _tt__ItemList_ElementItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_ElementItem));
                    //tempPtr->Message.tt__Message->Data->ElementItem->Name = (char *) soap_malloc(soap, sizeof(char) *128);                    
                    //tempPtr->Message.tt__Message->Data->ElementItem->Name = uStrGetCopy("Motion");
                    //tempPtr->Message.tt__Message->Data->ElementItem = NULL;

                    tempPtr->Message.tt__Message->Data->SimpleItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem));
                    tempPtr->Message.tt__Message->Data->SimpleItem->Name = (char *) soap_malloc(soap, sizeof(char) *128);
                    tempPtr->Message.tt__Message->Data->SimpleItem->Name = uStrGetCopy("State");

                    tempPtr->Message.tt__Message->Data->SimpleItem->Value = (char *) soap_malloc(soap, sizeof(char) *128);
                    if(on)
                    {
                        tempPtr->Message.tt__Message->Data->SimpleItem->Value = uStrGetCopy("true");
                    }
                    else
                    {
                        tempPtr->Message.tt__Message->Data->SimpleItem->Value = uStrGetCopy("false");
                    }
                }

                tempPtr->Message.tt__Message->Source = (struct tt__ItemList *)soap_malloc(soap, sizeof(struct tt__ItemList));
                if(tempPtr->Message.tt__Message->Source)
                {
                    //tempPtr->Message.tt__Message->Source->ElementItem = (struct _tt__ItemList_ElementItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_ElementItem));
                    //tempPtr->Message.tt__Message->Source->ElementItem->Name = (char *) soap_malloc(soap, sizeof(char) *128);
                    //tempPtr->Message.tt__Message->Source->ElementItem->Name = uStrGetCopy("Motion");
                    //tempPtr->Message.tt__Message->Source->ElementItem->Name =NULL;

                    tempPtr->Message.tt__Message->Source->SimpleItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem));
                    tempPtr->Message.tt__Message->Source->SimpleItem->Name = (char *) soap_malloc(soap, sizeof(char) *128);
                    tempPtr->Message.tt__Message->Source->SimpleItem->Name = uStrGetCopy("Source");

                    tempPtr->Message.tt__Message->Source->SimpleItem->Value = (char *) soap_malloc(soap, sizeof(char) *128);
                    tempPtr->Message.tt__Message->Source->SimpleItem->Value = uStrGetCopy("VideoSource_1");
                }
            }
        }
    }
    */
}

STATIC struct soap* onvifClientSoapInit(struct SOAP_ENV__Header *header, const char *was_To, const char *was_Action, int timeout)  
{  
    struct soap *soap = NULL;
    unsigned char macaddr[6];
    char msgId[ONVIF_ClIENT_UUID_LEN];
    unsigned int flagRand = 0;

    soap = soap_new();
    if(soap == NULL || NULL == header)
    {
        return NULL;  
    }

    soap_set_namespaces(soap, namespaces);

    if (timeout > 0)
    {
        soap->recv_timeout = timeout;
        soap->send_timeout = timeout;
        soap->connect_timeout = timeout;
    }
    else
    {
        soap->recv_timeout    = 10;
        soap->send_timeout    = 10;
        soap->connect_timeout = 10;
    }

    soap_default_SOAP_ENV__Header(soap, header);

    srand((int)time(0));
    flagRand = rand()%9000 + 1000;
    macaddr[0] = 0x1; macaddr[1] = 0x2; macaddr[2] = 0x3; macaddr[3] = 0x4; macaddr[4] = 0x5; macaddr[5] = 0x6;

    memset(msgId, 0, sizeof(msgId));
    snprintf(msgId, sizeof(msgId), "urn:uuid:%ud68a-1dd2-11b2-a105-%02X%02X%02X%02X%02X%02X",
             flagRand, macaddr[0], macaddr[1], macaddr[2], macaddr[3], macaddr[4], macaddr[5]);

    header->wsa__MessageID = soap_strdup(soap, msgId);
    if (!header->wsa__MessageID)
    {
        onvifSoapDestroy(soap);
        soap_free(soap);
        return NULL;
    }

    if (was_Action != NULL)
    {
        header->wsa__Action = soap_strdup(soap, was_Action);
        if (!header->wsa__Action)
        {
            onvifSoapDestroy(soap);
            soap_free(soap);
            return NULL;
        }
    }

    if (was_To != NULL)
    {
        header->wsa__To = soap_strdup(soap, was_To);
        if (!header->wsa__To)
        {
            onvifSoapDestroy(soap);
            soap_free(soap);
            return NULL;
        }
    }

    soap->header = header;

    return soap;
}  

STATIC int onvifClientBaseEventProcess(int on, int operation)
{
    int retval = 0;
    struct soap *soap = NULL;
    struct _wsnt__Notify notify_req;
    struct SOAP_ENV__Header header;
    char soap_endpoint[256];
    
    memset(soap_endpoint,0,sizeof(soap_endpoint));

    if(onvifServerGetClientAddr())
    {
        sprintf(soap_endpoint, onvifServerGetClientAddr());
    }
    else
    {
        vSotWarn(onvifClientlogName, "onvif client addr is NULL!\n");
        return ERROR;
    }

    soap = onvifClientSoapInit(&header, NULL, NULL, 3);
    if(NULL == soap)
    {
        return ERROR;
    }

    onvifClientBaseEventInfoSet(soap, &notify_req ,on ,operation);

    do
    {
        soap_send___tev__Notify(soap, soap_endpoint, NULL, &notify_req);
        if (soap->error)
        {
            //printf("[%s][%d]--->>> soap error: %d, %s, %s\n", __func__, __LINE__, soap->error, *soap_faultcode(soap), *soap_faultstring(soap));  
            retval = soap->error;
            break;
        }
        else
        {
            //printf("[%s][%d] Get soap_send___tev__Notify success !\n", __func__, __LINE__);  
        }
    }while(0);

    soap_destroy(soap);
    soap_end(soap);
    soap_free(soap);

    return retval; 
}

void onvifClientSendEventTimerProcess(int on)
{
    if(gOnvifClientEventStatus.sendTimerId > 0)
    {
        uTimerDel(gOnvifClientEventStatus.sendTimerId);
        gOnvifClientEventStatus.sendTimerId = 0;
    }
}

void  onvifClientSendBaseEventPostRequest(int32_t on, int operation)
{    
    if(0 == operation)
    {
        if(onvifServerGetClientAddr())
        {
            onvifClientBaseEventProcess(on, operation);
            gOnvifClientEventStatus.status = on;
            if(gOnvifClientEventStatus.sendTimerId > 0)
            {
                uTimerDel(gOnvifClientEventStatus.sendTimerId);
                gOnvifClientEventStatus.sendTimerId = 0;
            }
        }
        else
        {
            vSotWarn(onvifClientlogName, "onvif client addr is NULL!\n");
        }
    }
    else
    {
        if(gOnvifClientEventStatus.status != on && operation == 1 && gOnvifClientEventStatus.sendTimerId == 0)
        {
            if(onvifServerGetClientAddr())
            {
                gOnvifClientEventStatus.sendTimerId = uTimerAdd((void*) onvifClientSendEventTimerProcess, NULL, 2000);
                gOnvifClientEventStatus.status = on;
                onvifClientBaseEventProcess(on, operation);
            }
        }
    }
    
    return ;
}


