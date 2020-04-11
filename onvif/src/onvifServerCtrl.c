#include <sys/socket.h>
#include "onvifApi.h"
#include "logApi.h"
#include "osaTask.h"
#include "nsmap.h"

#define ONVIF_SERVER_TIMEOUT -(200 * 1000)

static const char *onvifSvrCtrl      = "onvif.server ctrl";
static bool_t      onvifServerStatus = FALSE;

static struct soap *soapUdpInit(int32_t backlog)
{
    struct soap   *soap;
    struct ip_mreq mcast;

    #define ONVIF_DISCOVER_PORT    3702
    #define ONVIF_DISCOVER_ADDRESS "239.255.255.250"

    soap = soap_new();
    if (NULL == soap)
    {
        logWarn(onvifSvrCtrl, "%s, soap_new error.", __FUNCTION__);
        return NULL;
    }

    soap_init1(soap, SOAP_IO_UDP | SOAP_XML_IGNORENS);
    soap_set_namespaces(soap, namespaces);

    soap->recv_timeout = ONVIF_SERVER_TIMEOUT;
    soap->send_timeout = ONVIF_SERVER_TIMEOUT;

    if (!soap_valid_socket(soap_bind(soap, NULL, ONVIF_DISCOVER_PORT, backlog)))
    {
        logWarn(onvifSvrCtrl, "%s, backlog = [%d], soap_bind error.", __FUNCTION__, backlog);

        onvifSoapDestroy(soap);
        onvifSoapFree(soap);

        return NULL;
    }

    mcast.imr_multiaddr.s_addr = inet_addr(ONVIF_DISCOVER_ADDRESS);
    mcast.imr_interface.s_addr = htonl(INADDR_ANY);

    if (0 > setsockopt(soap->master, IPPROTO_IP, IP_ADD_MEMBERSHIP, (char *)&mcast, sizeof(mcast)))
    {
        logWarn(onvifSvrCtrl, "%s, setsockopt error.", __FUNCTION__);

        onvifSoapDestroy(soap);
        onvifSoapFree(soap);

        return NULL;
    }

    return soap;
}

static struct soap *soapTcpInit(int32_t backlog, int32_t port)
{
    struct soap *soap;

    soap = soap_new();
    if (NULL == soap)
    {
        logWarn(onvifSvrCtrl, "%s, soap_new error.", __FUNCTION__);
        return NULL;
    }

    soap_init1(soap, SOAP_XML_IGNORENS);
    soap_set_namespaces(soap, namespaces);

    soap->recv_timeout   = ONVIF_SERVER_TIMEOUT;
    soap->send_timeout   = ONVIF_SERVER_TIMEOUT;
    soap->accept_timeout = ONVIF_SERVER_TIMEOUT;

    if (!soap_valid_socket(soap_bind(soap, NULL, port, backlog)))
    {
        logWarn(onvifSvrCtrl, "%s, port = [%d], backlog = [%d], soap_bind error.", __FUNCTION__, port, backlog);

        onvifSoapDestroy(soap);
        onvifSoapFree(soap);

        return NULL;
    }

    return soap;
}

static void onvifServerProcess(struct soap *soap)
{
    soap_serve(soap);
    soap_destroy(soap);
    soap_end(soap);
}

static void onvifServerTask(int32_t backlog, int32_t port)
{
    struct soap *soapUdp;
    struct soap *soapTcp;

    soapUdp = soapUdpInit(backlog);
    if (NULL == soapUdp)
    {
        return;
    }

    soapTcp = soapTcpInit(backlog, port);
    if (NULL == soapTcp)
    {
        onvifSoapDestroy(soapUdp);
        onvifSoapFree(soapUdp);

        return;
    }

    logInfo(onvifSvrCtrl, "%s start.", __FUNCTION__);

    onvifServerStatus = TRUE;

    while (TRUE == onvifServerStatus)
    {
        onvifServerProcess(soapUdp);

        if (soap_accept(soapTcp) > 0)
        {
            onvifServerProcess(soapTcp);
        }
    }

    logInfo(onvifSvrCtrl, "%s stop.", __FUNCTION__);

    soap_free(soapUdp);
    soap_free(soapTcp);
}

void onvifServerTaskStart(int32_t backlog, int32_t listenPort)
{
    taskSpawn("tOnvif", 130, 0, 10 * 1024, (FUNCPTR)onvifServerTask, backlog, listenPort, 0, 0, 0, 0, 0, 0, 0, 0);
}

void onvifServerTaskStop(void)
{
    onvifServerStatus = FALSE;
}

