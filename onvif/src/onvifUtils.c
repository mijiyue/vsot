#include "coreBaseTypes.h"
#include "stdsoap2.h"
#include "wsaapi.h"

const char *onvifRandUuid(struct soap *soap)
{
    return soap_wsa_rand_uuid(soap);
}

struct soap *onvifSoapNew(int32_t timeout)
{
    struct soap *soap;

    soap = soap_new();
    if (NULL == soap)
    {
        return NULL;
    }

    soap_set_namespaces(soap, namespaces);

    soap->recv_timeout    = timeout;
    soap->send_timeout    = timeout;
    soap->connect_timeout = timeout;

    return soap;
}

void onvifSoapDestroy(struct soap *soap)
{
    if (NULL == soap)
    {
        return;
    }

    soap_destroy(soap);
    soap_end(soap);
}

void onvifSoapFree(struct soap *soap)
{
    if (NULL == soap)
    {
        return;
    }

    soap_free(soap);
}

