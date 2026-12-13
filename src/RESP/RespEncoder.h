#include <vector>
#include <string_view>
#include <string>

enum class splitCommandStatus{
    ok,

};

class RespEncoder{
public:
    //将用户输入的命令拆分成数组形式
    splitCommandStatus splitCommandLine(std::string command,std::vector<std::string>& outArgs){
        
    }


    //SET name hello world
    //*3\r\n$3\r\nSET\r\n$4\r\nname\r\n$11\r\nhello world\r\n
    void encode(std::vector<std::string_view>& args,std::string& outPut){
        outPut.append("*"+std::to_string(args.size())+"\r\n");

        for(std::string_view arg:args){
            outPut.append("$"+std::to_string(arg.size())+"\r\n");
            outPut.append(arg.data(),arg.size());
            outPut.append("\r\n");
        }
    }

private:

};