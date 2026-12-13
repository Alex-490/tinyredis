#include <vector>
#include <string>
#include <optional>
#include <variant>
#include "ZSetValue.h"

enum class execStatus{
    invalidArgs,
    ok,
    notFoundKey,
    notFoundValue,
    wrongType,
    error
};

struct execResult{
    execResult()=default;

    execResult(execStatus status):status_(status){}
    
    //get+mget
    execResult(execStatus status,std::vector<std::optional<std::string>> strVal):
        status_(status),
        strVal_(std::move(strVal)){}

    //set
    execResult(execStatus status,bool mutated):
        status_(status),
        mutated_(mutated){}

    //exist
    static execResult exist(execStatus status,bool exist){
        execResult r;
        r.status_=status;
        r.exist_=exist;
        return r;
    }

    execResult(execStatus status,bool mutated,std::vector<std::optional<std::string>> strVal,
        int64_t cnt,std::string errMsg):
        status_(status),
        mutated_(mutated),
        strVal_(strVal),
        cnt_(cnt),
        errMsg_(std::move(errMsg)){}

    execStatus status_=execStatus::error;//del
    bool exist_=false;//exist
    bool mutated_=false;
    std::vector<std::optional<std::string>> strVal_{};//get+mget
    std::optional<int64_t> cnt_=std::nullopt;
    std::optional<size_t> len_=std::nullopt;//STRLEN
    std::optional<double> score_=std::nullopt;//ZSCORE
    std::optional<size_t> rank_=std::nullopt;//ZRANK
    std::string errMsg_{};
    std::variant<
        std::vector<std::string>,
        std::vector<std::pair<std::string,std::string>>,
        std::vector<ZSetEntry>
    > values_;
};