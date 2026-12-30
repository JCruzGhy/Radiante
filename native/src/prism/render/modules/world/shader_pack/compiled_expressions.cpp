#include "prism/render/modules/world/shader_pack/compiled_expressions.hpp"

#include <tinyexpr.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <string_view>
#include <utility>
#include <vector>

namespace shader_pack {

namespace {

constexpr double kTrue = 1.0;
constexpr double kFalse = 0.0;

double ifThenElse(double condition, double then, double otherwise) {
    return condition != 0.0 ? then : otherwise;
}

bool isOwnName(std::string_view name) {
    return name == "if" || name == "true" || name == "false";
}

// The names an expression mentions, each once: variables, and tinyexpr's own functions too.
std::vector<std::string> namesIn(const std::string &expression) {
    std::vector<std::string> names;
    for (const char *at = expression.c_str(); *at != '\0';) {
        const auto letter = static_cast<unsigned char>(*at);
        if (std::isdigit(letter) != 0 || *at == '.') {
            // Read as tinyexpr reads a number, so that the e of 1e3 is no name.
            char *end = nullptr;
            std::strtod(at, &end);
            at = end != at ? end : at + 1;
            continue;
        }
        if (std::isalpha(letter) == 0) {
            at++;
            continue;
        }
        const char *start = at;
        while (std::isalnum(static_cast<unsigned char>(*at)) != 0 || *at == '_') at++;
        std::string name(start, at);
        if (!isOwnName(name) && std::find(names.begin(), names.end(), name) == names.end()) {
            names.push_back(std::move(name));
        }
    }
    return names;
}

} // namespace

struct CompiledExpressions::Compiled {
    struct Name {
        std::string name;
        // Whether it stood for something when this was compiled; one that did not is left to tinyexpr.
        bool known = false;
    };

    std::vector<Name> names;
    // What the compiled expression reads, by the same index: never resized once compiled.
    std::vector<double> values;
    te_expr *expression = nullptr;

    ~Compiled() {
        te_free(expression);
    }

    void compile(const std::string &text) {
        te_free(std::exchange(expression, nullptr));
        // The order ExpressionScope gives its table.
        std::vector<te_variable> table;
        table.push_back({"true", &kTrue, TE_VARIABLE, nullptr});
        table.push_back({"false", &kFalse, TE_VARIABLE, nullptr});
        for (size_t i = 0; i < names.size(); i++) {
            if (names[i].known) table.push_back({names[i].name.c_str(), &values[i], TE_VARIABLE, nullptr});
        }
        table.push_back({"if", reinterpret_cast<const void *>(&ifThenElse), TE_FUNCTION3 | TE_FLAG_PURE, nullptr});
        int error = 0;
        expression = te_compile(text.c_str(), table.data(), static_cast<int>(table.size()), &error);
    }
};

CompiledExpressions::CompiledExpressions() = default;

CompiledExpressions::~CompiledExpressions() = default;

std::optional<double> CompiledExpressions::evaluate(const std::string &expression, const Lookup &lookup) {
    std::scoped_lock lock(mutex_);
    std::unique_ptr<Compiled> &kept = compiled_[expression];
    bool current = kept != nullptr;
    if (!current) {
        kept = std::make_unique<Compiled>();
        for (std::string &name : namesIn(expression)) kept->names.push_back({.name = std::move(name)});
        kept->values.resize(kept->names.size());
    }
    for (size_t i = 0; i < kept->names.size(); i++) {
        Compiled::Name &name = kept->names[i];
        const std::optional<double> value = lookup(name.name);
        kept->values[i] = value.value_or(0.0);
        if (name.known == value.has_value()) continue;
        name.known = value.has_value();
        current = false;
    }
    if (!current) {
        kept->compile(expression);
        return std::nullopt;
    }
    if (kept->expression == nullptr) return std::nullopt;
    return te_eval(kept->expression);
}

} // namespace shader_pack
