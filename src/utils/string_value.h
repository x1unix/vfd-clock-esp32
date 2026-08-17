#pragma once

#include <string>
#include <string_view>
#include <variant>

/**
 * A string value that either borrows static storage or owns a dynamic string.
 */
class StringValue {
private:
  std::variant<std::string_view, std::string> m_value;

  explicit StringValue(std::string_view value);
  explicit StringValue(std::string value);

public:
  StringValue();
  StringValue(const StringValue&) = delete;
  StringValue& operator=(const StringValue&) = delete;
  StringValue(StringValue&&) noexcept = default;
  StringValue& operator=(StringValue&&) noexcept = default;

  /**
   * Creates a non-owning value. The referenced storage must outlive this object.
   */
  static StringValue fromStatic(std::string_view value);

  /**
   * Creates a value that owns its string storage.
   */
  static StringValue fromOwned(std::string value);

  /**
   * Returns a non-owning view valid until this value is modified or destroyed.
   */
  [[nodiscard]] std::string_view view() const;
};
