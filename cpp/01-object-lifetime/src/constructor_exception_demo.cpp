/**
 * 题目: 构造函数抛异常时，哪些析构函数会运行
 * 标签: RAII, 构造函数, 栈展开, 异常安全
 *
 * 编译运行:
 * c++ -std=c++17 -Wall -Wextra cpp/01-object-lifetime/src/constructor_exception_demo.cpp -o /tmp/constructor_exception_demo
 * /tmp/constructor_exception_demo
 */

#include <cstdio>
#include <exception>
#include <stdexcept>

class ExpectedFailure : public std::exception {
public:
  const char *what() const noexcept override { return "模拟构造失败"; }
};

class RawOwner {
public:
  RawOwner(std::FILE *&allocated, bool &destroyed) : destroyed_(destroyed) {
    file_ = std::tmpfile();
    if (!file_) {
      throw std::runtime_error("无法创建临时文件");
    }
    allocated = file_;
    std::puts("裸指针：文件已打开，即将抛异常");
    throw ExpectedFailure();
  }

  ~RawOwner() {
    destroyed_ = true;
    std::puts("RawOwner 析构");
    std::fclose(file_);
  }

private:
  std::FILE *file_ = nullptr;
  bool &destroyed_;
};

class File {
public:
  explicit File(bool &closed) : closed_(closed), file_(std::tmpfile()) {
    if (!file_) {
      throw std::runtime_error("无法创建临时文件");
    }
    std::puts("RAII 成员：文件已打开");
  }

  ~File() {
    closed_ = std::fclose(file_) == 0;
    std::puts(closed_ ? "File 析构：文件已关闭" : "File 析构：关闭文件失败");
  }

  File(const File &) = delete;
  File &operator=(const File &) = delete;

private:
  bool &closed_;
  std::FILE *file_;
};

class RaiiOwner {
public:
  RaiiOwner(bool &closed, bool &destroyed, bool fail)
      : file_(closed), destroyed_(destroyed) {
    std::puts("RaiiOwner 构造函数体");
    if (fail) {
      throw ExpectedFailure();
    }
  }

  ~RaiiOwner() {
    destroyed_ = true;
    std::puts("RaiiOwner 析构");
  }

private:
  File file_;
  bool &destroyed_;
};

int main() {
  try {
    std::FILE *allocated = nullptr;
    bool raw_destroyed = false;
    try {
      RawOwner owner(allocated, raw_destroyed);
      throw std::runtime_error("RawOwner 应当构造失败");
    } catch (const ExpectedFailure &e) {
      std::printf("捕获异常：%s\n", e.what());
    }
    if (!allocated) {
      throw std::runtime_error("未记录裸指针资源");
    }
    const int close_result = std::fclose(allocated);
    std::puts("测试代码手动关闭裸指针资源");
    if (raw_destroyed || close_result != 0) {
      throw std::runtime_error("裸指针场景的析构或清理结果不符合预期");
    }

    bool closed = false;
    bool destroyed = false;
    try {
      RaiiOwner owner(closed, destroyed, true);
      throw std::runtime_error("RaiiOwner 应当构造失败");
    } catch (const ExpectedFailure &e) {
      std::printf("捕获异常：%s\n", e.what());
    }
    if (!closed || destroyed) {
      throw std::runtime_error("构造失败时成员或外层对象的析构结果不符合预期");
    }

    closed = false;
    destroyed = false;
    {
      RaiiOwner owner(closed, destroyed, false);
      std::puts("RaiiOwner 构造成功，准备离开作用域");
    }
    if (!closed || !destroyed) {
      throw std::runtime_error("构造成功后的析构结果不符合预期");
    }

    std::puts("所有场景符合预期");
  } catch (const std::exception &e) {
    std::fprintf(stderr, "测试失败：%s\n", e.what());
    return 1;
  }
}
