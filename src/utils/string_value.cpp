#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include "string_value.h"

StringValue::StringValue() : m_value(std::string_view{}) {}

StringValue::StringValue(std::string_view value) : m_value(value) {}

StringValue::StringValue(std::string value) : m_value(std::move(value)) {}

StringValue StringValue::fromStatic(std::string_view value) {
  return StringValue(value);
}

StringValue StringValue::fromOwned(std::string value) {
  return StringValue(std::move(value));
}

std::string_view StringValue::view() const {
  if (const auto* borrowed = std::get_if<std::string_view>(&m_value)) {
    return *borrowed;
  }

  if (const auto* owned = std::get_if<std::string>(&m_value)) {
    return *owned;
  }

  return {};
}
