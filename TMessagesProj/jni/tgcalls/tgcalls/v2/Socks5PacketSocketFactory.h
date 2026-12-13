#ifndef TGCALLS_SOCKS5_PACKET_SOCKET_FACTORY_H_
#define TGCALLS_SOCKS5_PACKET_SOCKET_FACTORY_H_

#include <memory>
#include <string>

#include "api/environment/environment.h"
#include "api/packet_socket_factory.h"
#include "api/async_dns_resolver.h"
#include "rtc_base/socket_address.h"
#include "rtc_base/socket_factory.h"

#include "Socks5UdpSocket.h"

namespace tgcalls {

// pelegram: never answers, so a call in the VPN cannot look up a name past the tunnel
class UnansweredDnsResolver : public webrtc::AsyncDnsResolverInterface, public webrtc::AsyncDnsResolverResult {
public:
    virtual void Start(const webrtc::SocketAddress &addr, absl::AnyInvocable<void()> callback) override {
    }

    virtual void Start(const webrtc::SocketAddress &addr, int family, absl::AnyInvocable<void()> callback) override {
    }

    virtual const webrtc::AsyncDnsResolverResult &result() const override {
        return *this;
    }

    virtual bool GetResolvedAddress(int family, webrtc::SocketAddress *addr) const override {
        return false;
    }

    virtual int GetError() const override {
        return -1;
    }
};

// pelegram: the socket factory of a call in the VPN, every UDP socket is relayed through the
// local SOCKS5 proxy via UDP ASSOCIATE. This is how a call reaches Telegram's
// reflectors (1:1, NativeNetworkingImpl) and group call servers (GroupNetworkManager)
// through the embedded VPN: they answer UDP, so we keep the media UDP and tunnel
// it, instead of a TCP CONNECT tunnel they ignore. TCP and connected UDP sockets would
// go past the proxy, so they are refused and the candidate fails. Host names are not
// resolved for the same reason, Telegram sends its call servers as addresses
class Socks5PacketSocketFactory : public webrtc::PacketSocketFactory {
public:
    Socks5PacketSocketFactory(webrtc::SocketFactory *socketFactory, webrtc::SocketAddress proxyAddress) :
    _socketFactory(socketFactory),
    _proxyAddress(proxyAddress) {
    }

    virtual ~Socks5PacketSocketFactory() {
    }

    virtual std::unique_ptr<webrtc::AsyncPacketSocket> CreateUdpSocket(const webrtc::Environment &env, const webrtc::SocketAddress &address, uint16_t min_port, uint16_t max_port) override {
        return webrtc::Socks5UdpSocket::Create(env, _socketFactory, _proxyAddress);
    }

    virtual std::unique_ptr<webrtc::AsyncListenSocket> CreateServerTcpSocket(const webrtc::Environment &env, const webrtc::SocketAddress &local_address, uint16_t min_port, uint16_t max_port, int opts) override {
        return nullptr;
    }

    virtual std::unique_ptr<webrtc::AsyncPacketSocket> CreateClientTcpSocket(const webrtc::Environment &env, const webrtc::SocketAddress &local_address, const webrtc::SocketAddress &remote_address, const webrtc::PacketSocketTcpOptions &tcp_options) override {
        return nullptr;
    }

    virtual std::unique_ptr<webrtc::AsyncPacketSocket> CreateClientUdpSocket(const webrtc::Environment &env, const webrtc::SocketAddress &local_address, const webrtc::SocketAddress &remote_address, uint16_t min_port, uint16_t max_port, const webrtc::PacketSocketTcpOptions &options) override {
        return nullptr;
    }

    virtual std::unique_ptr<webrtc::AsyncDnsResolverInterface> CreateAsyncDnsResolver() override {
        return std::make_unique<UnansweredDnsResolver>();
    }
private:
    webrtc::SocketFactory *_socketFactory = nullptr;
    webrtc::SocketAddress _proxyAddress;
};

} // namespace tgcalls

#endif
