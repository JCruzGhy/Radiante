// CompiledExpressions: the same numbers as working an expression out from scratch, whatever changes in between.
#include "prism/render/modules/world/shader_pack/compiled_expressions.hpp"

#include <cmath>
#include <cstdio>
#include <map>

namespace {
int failures = 0;

void check(bool holds, const char *what) {
    if (holds) return;
    std::printf("FAILED: %s\n", what);
    failures++;
}

bool is(const std::optional<double> &number, double expected) {
    return number.has_value() && std::fabs(*number - expected) < 1e-9;
}
} // namespace

int main() {
    shader_pack::CompiledExpressions expressions;
    std::map<std::string, double> known{{"WIDTH", 1920.0}, {"READY", 0.0}};
    const auto numberOf = [&](const std::string &name) -> std::optional<double> {
        const auto found = known.find(name);
        if (found == known.end()) return std::nullopt;
        return found->second;
    };
    const auto evaluate = [&](const char *expression) { return expressions.evaluate(expression, numberOf); };

    check(!evaluate("ceil(WIDTH / 8)").has_value(), "the first time it is left to the caller, who checks it");
    check(is(evaluate("ceil(WIDTH / 8)"), 240.0), "then it is worked out, with tinyexpr's own functions");
    known["WIDTH"] = 1281.0;
    check(is(evaluate("ceil(WIDTH / 8)"), 161.0), "with the numbers of now");

    evaluate("!READY && true");
    check(is(evaluate("!READY && true"), 1.0), "a condition");
    known["READY"] = 1.0;
    check(is(evaluate("!READY && true"), 0.0), "that no longer holds");

    evaluate("if(READY, 1e2, 0.5)");
    check(is(evaluate("if(READY, 1e2, 0.5)"), 100.0), "a number's exponent is no name");

    check(!evaluate("LATER + 1").has_value() && !evaluate("LATER + 1").has_value(), "an unknown name is never worked out");
    known["LATER"] = 4.0;
    check(!evaluate("LATER + 1").has_value(), "a name that is new is checked by the caller first");
    check(is(evaluate("LATER + 1"), 5.0), "and worked out from then on");
    known.erase("LATER");
    check(!evaluate("LATER + 1").has_value(), "one that is gone is not remembered");

    check(!evaluate("3 +").has_value() && !evaluate("3 +").has_value(), "what does not parse is left to the caller");
    if (failures == 0) std::printf("compiled expressions: ok\n");
    return failures == 0 ? 0 : 1;
}
