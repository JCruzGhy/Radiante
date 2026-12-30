#pragma once

#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>

namespace shader_pack {

// Expressions kept compiled from one frame to the next. A shader pack's scripts have about a hundred worked out for every
// picture, and reading each one again with the names of every setting took longer than recording the passes they decide on.
class CompiledExpressions {
  public:
    // The number a name stands for now, or nothing.
    using Lookup = std::function<std::optional<double>(const std::string &name)>;

    CompiledExpressions();
    ~CompiledExpressions();

    // Nothing the first time, or when the names in it that stand for something are others than before, or when it does
    // not parse: the caller then works it out with ExpressionScope, which checks everything and names what is wrong.
    std::optional<double> evaluate(const std::string &expression, const Lookup &lookup);

  private:
    struct Compiled;

    std::mutex mutex_;
    std::unordered_map<std::string, std::unique_ptr<Compiled>> compiled_;
};

} // namespace shader_pack
