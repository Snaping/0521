#pragma once
#include "Common.h"
#include <wincrypt.h>
#pragma comment(lib, "crypt32.lib")

class SslHandler {
public:
    SslHandler();
    ~SslHandler();

    bool initialize();
    bool createCertificate(const std::string& host);
    PCCERT_CONTEXT getCertificate() const { return m_certContext; }
    HCRYPTPROV getProv() const { return m_hProv; }

    static std::string generateCertificatePem(const std::string& host);

private:
    bool m_initialized;
    HCRYPTPROV m_hProv;
    PCCERT_CONTEXT m_certContext;
    PCCERT_CONTEXT m_rootCert;

    bool createRootCertificate();
    bool installRootCertificate();
};
