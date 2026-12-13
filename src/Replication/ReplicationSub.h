#include <string>
#include <muduo/net/TcpConnection.h>
#include <muduo/net/TcpClient.h>
#include <muduo/net/InetAddress.h>
#include <muduo/net/EventLoop.h>

//一个从节点
class ReplicationSub{
public:
    ReplicationSub();

    bool connect(){
        muduo::net::InetAddress addr(masterIp_,masterPort_);
        client_=std::make_unique<muduo::net::TcpClient>(loop_);
        std::bind()
    }
private:
    std::string masterIp_;
    uint16_t masterPort_;
    muduo::net::TcpConnectionPtr connect_;
    std::unique_ptr<muduo::net::TcpClient> client_;
    muduo::net::EventLoop loop_;
};