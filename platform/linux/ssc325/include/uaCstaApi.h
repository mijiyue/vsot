#ifndef UACSTA_API_H
#define UACSTA_API_H

#include "uaCstaHook.h"

int uaCSTAInit(PUACSTA_OP Op);

/********************************************************************
*         收到 CSTA Application 发来的inform,处理inform并返回结果   *
*   输入: cstaLine对应sip线  informBody invite消息体。              *
*   返回: Ret,保存200OK或415的消息体。                              *
*         成功OK(SIP 响应200OK)  失败ERROR(SIP响应415)              *
*********************************************************************/
int cstaInformRecv(int cstaLine, char *informBody, char **ret);

/********************************************************************
*         收到 CSTA Application 发来的Invite,处理Invite并返回结果   *
*   输入: cstaLine对应sip线  InviteBody invite消息体。              *
*   返回: Ret,保存200OK或415的消息体。                              *
*         成功OK(SIP 响应200OK)  失败ERROR(SIP响应415)              *
*********************************************************************/
int cstaInviteRecv(int cstaLine, char *inviteBody, char **ret);

/*判断csta通话是否已创建*/
int uaCstaCallWhetherHaveCreated(int chan, const char *number, const char *hostUri);

int uaCstaConnectBackInService(int cstaLine, const char *cstaBindLineUri);

/*准备发起呼叫*/
int uaCstaConnectServiceInitiated(int cstaLine, int chan, const char *peerNumber, const char *hostUri, const char *remoteUri);

/*发起呼叫状态*/
int uaCstaConnectOriginated(int cstaLine, int chan, const char *peerNumber, const char *hostUri, const char *remoteUri);
/*回铃(主叫)/振铃(被叫)状态*/
int uaCstaConnectDelivered(int cstaLine, int chan, const char *peerNumber, const char *hostUri, const char *remoteUri);

int uaCstaConnectRing(int cstaLine, int chan, const char *peerNumber, const char *hostUri, const char *remoteUri);

/*被转移或前转回铃(主叫)*/
int uaCstaBeTransferedConnectDelivered(int cstaLine, int chan, const char *oldPeerNumber, const char *newPeerNumber, const char *hostUri, const char *remoteUri, int isBeFwd);

/*通话状态*/
int uaCstaConnectEstablished(int cstaLine, int chan, const char *peerNumber, const char *hostUri, const char *peerUri);

/*被转移结束*/
int uaCstaBeTransferedConnectCleared(int cstaLine, int chan, const char *peerNumber, const char *hostUri, int isFrom);

/*结束*/
int uaCstaConnectCleared(int cstaLine, int chan, const char *peerNumber, const char *hostUri, int isCalling);
/*通话被hold*/
int uaCstaConnectHeld(int cstaLine, int chan, const char *peerNumber, const char *hostUri);
/*解除hold*/
int uaCstaConnectRetrieved(int cstaLine, int chan, const char *peerNumber, const char *hostUri);

/*前转*/
int uaCstaConnectDiverted(int cstaLine, int chan, const char *peerNumber, const char *divertedTo, const char *hostUri);

/*盲转/出席转/半出席转*/
int uaCstaConnectTransfered(int cstaLine, int chan, const char *oldCall, int chan2, const char *newCall, const char *hostUri);
/*转移成功*/
int uaCstaConnectTransferSuccess(int cstaLine, int chan, const char *peerNumber, const char *hostUri);
/*转移失败*/
int uaCstaConnectTransferFailed(int cstaLine, int chan, const char *peerNumber, const char *hostUri, const char *remoteUri);

/*建立三方*/
int uaCstaConnectConferenced(int cstaLine, int activeChan, int holdChan, const char *hostUri);

/*解除三方*/
int uaCstaConnectConferenceSplited(int cstaLine, int activeChan, const char *remoteNumber, const char *hostUri, const char *remoteUri);

/*呼叫失败*/
int uaCstaConnectFailed(int cstaLine, int chan, const char *peerNumber, const char *hostUri);

/* DND 状态*/
int uaCstaDndStaus(int cstaLine, int status, const char *hostUri);

/*forwarding设置事件*/
int uaCstaForwarding(int cstaLine, const char *hostUri, 
    const char *destination, int status, char *type, int timeout);

/* MWI 事件 */
int uaCstaMWIStatus(int cstaLine, int status);

const char *uaCstaTaskNameGet();
#endif

