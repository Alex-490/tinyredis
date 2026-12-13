#include <deque>
#include <cstddef>
#include <string>
#include <optional>
#include <vector>
#include <functional>

class ListValue{
public:
    ListValue() = default;

    // 两端插入
    size_t PushFront(std::string value);
    size_t PushBack(std::string value);

    // 两端删除
    std::optional<std::string> PopFront();
    std::optional<std::string> PopBack();

    // 根据下标获取元素，支持负数
    std::optional<std::string> Index(int64_t index) const;

    // 根据下标修改元素
    bool SetAt(int64_t index, std::string value);

    // 根据范围获取元素，结束位置包含在内
    std::vector<std::string> Range(
        int64_t start,
        int64_t stop
    ) const;

    // 在指定元素之前或之后插入
    std::optional<size_t> InsertBefore(
        const std::string& pivot,
        std::string value
    );

    std::optional<size_t> InsertAfter(
        const std::string& pivot,
        std::string value
    );

    // 删除指定元素
    size_t Remove(
        std::string_view value,
        int64_t count = 0
    );

    // 保留指定范围的元素
    void Trim(int64_t start, int64_t stop);

    // 获取列表长度
    size_t Size() const;

    bool Empty() const;

    void Clear();

    // 遍历列表
    void ForEach(
        const std::function<void(const std::string&)>& callback
    ) const;

    size_t ApproximateMemoryUsage() const;

private:
    std::deque<std::string> data_;
};