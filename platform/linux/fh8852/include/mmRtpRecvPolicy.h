/*
 * @file mmRtpRecvPolicy.h
 * @brief RTP receive policy 提供的对外接口
*/

#ifndef RTP_RECV_POLICY_H
#define RTP_RECV_POLICY_H

#include "coreBaseTypes.h"
#include "mmDefs.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    RRP_DROPPED=0,
    RRP_PASSED=1
}rtpRecvPolicy_e;

typedef enum
{
    RRP_RELAY_DELAY_NONE = 0,
    RRP_RELAY_DELAY_ONCE = 1,
    RRP_RELAY_DELAY_EVERYTIME = 2,
    
}rtpRecvDelayType_e;

typedef union
{
    uint32_t v4;
    uint8_t v6[MM_MAXIPV6_ADDR_LEN];
}rtpRecvPolicyAddr_u;

typedef struct
{
    rtpRecvPolicyAddr_u *addr;         /**< @brief 协商的ip地址 */
    uint16_t rtpPort;      /**< @brief 协商的rtp端口 */
    uint16_t rtcpPort;     /**< @brief 协商的rtcp端口 */
    rtpRecvPolicyAddr_u *usingAddr;    /**< @brief 实际生效的ip地址 */
    uint16_t usingRtpPort; /**< @brief 实际生效的rtp端口 */
    uint16_t usingRtcpPort;/**< @brief 实际生效的rtcp端口 */
    int16_t count1;        /**< @brief 使用协商的数据收发包时收到其他rtp包的策略控制，(连续收到5个包时,接收该地址下的rtp包) */
    int16_t count2;        /**< @brief 使用非协商的数据收发包时收到其他rtp包的策略控制 (连续收到5个包时,接收该地址下的rtp包) */
    rtpRecvDelayType_e delayType;  /**< @brief rtpdelay 策略， 0不延迟，1延迟一次，2每个包都延迟*/
    uint32_t delayTime;            /**< @brief 要延迟的tick数目*/
}rtpRecvPolicy_t;

/**
 * @brief 创建一个RTP recvPolicy
 * @param addr 发送源 IP
 * @param rtpPort 发送源 RTP port
 * @param rtcpPort 发送源 RTCP port
 * @return policyId or 0
 */
rtpRecvPolicy_t* rtpRecvPolicyNew(rtpRecvPolicyAddr_u addr, uint16_t rtpPort, uint16_t rtcpPort);

/**
 * @brief 释放一个RTP recvPolicy
 * @return void
 */
void rtpRecvPolicyDel(rtpRecvPolicy_t *rtpPolicy);

/*
* @brief 修改RTP recvPolicy配置
* @param rrp  recvPolicy
* @param addr 发送源 IP
* @param rtpPort 发送源 RTP port
* @param rtcpPort 发送源 RTCP port
* @return policyId
*/
void rtpRecvPolicySet(rtpRecvPolicy_t *rrp, rtpRecvPolicyAddr_u addr, uint16_t rtpPort, uint16_t rtcpPort);

/*
* @brief 检查RTP/RTCP是否要接收
* @param policy recvPolicy
* @param addr 发送源 IP
* @param rtpPort 发送源 port
* @param portType port类型: RRP_RTCP/RRP_RTP
* @return rrp_ret_e - RRP_DROPPED丢弃; RRP_PASSED 接收
* @NOTE 注意这里的字节序一定要和rtpRecvPolicyNew或rtpRecvPolicySet里的字节序保持一致
*/
rtpRecvPolicy_e rtpRecvCheck(rtpRecvPolicy_t *policy, rtpRecvPolicyAddr_u addr, uint16_t port, mmPacketType_e portType);


#ifdef __cplusplus
}
#endif

#endif


