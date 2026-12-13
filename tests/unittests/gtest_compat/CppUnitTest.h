#pragma once

// Subset of the MSVC CppUnitTest API on top of GoogleTest, used by the CMake build.
// Each TEST_METHOD is registered as the GoogleTest case <file stem>_<TEST_CLASS>.<TEST_METHOD>.

#include <gtest/gtest.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <cwchar>
#include <iostream>
#include <ranges>
#include <source_location>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>

namespace Microsoft::VisualStudio::CppUnitTestFramework
{
  template<typename Q>
  std::wstring ToString(Q const& value);

  namespace Detail
  {
    // Code unit as unsigned, so signed char / wchar_t values outside ASCII are not taken as negative
    template<typename TChar>
    constexpr auto CodeUnit(TChar ch) noexcept
    {
      return static_cast<std::make_unsigned_t<TChar>>(ch);
    }

    template<typename TChar>
    constexpr bool IsAscii(TChar ch) noexcept
    {
      return CodeUnit(ch) < 128;
    }

    inline std::string Narrow(std::wstring_view text)
    {
      auto result = std::string{};
      result.reserve(text.size());
      for (auto const ch : text)
        result.push_back(IsAscii(ch) ? static_cast<char>(ch) : '?');
      return result;
    }

    inline std::string Narrow(wchar_t const* text) { return text ? Narrow(std::wstring_view(text)) : std::string("(null)"); }

    inline std::string Quote(char const* text) { return text ? std::string(text) : std::string("(null)"); }

    inline std::wstring Widen(std::string_view text) { return std::wstring(text.begin(), text.end()); }

    // Thrown after a failure is reported to stop the test method, like CppUnitTest does.
    struct AssertFailure
    {};

    [[noreturn]] inline void Fail(std::string const& what, wchar_t const* message, std::source_location const& location)
    {
      ADD_FAILURE_AT(location.file_name(), static_cast<int>(location.line())) << what << (message ? " - " + Narrow(message) : std::string{});
      throw AssertFailure{};
    }

    template<typename T>
    std::string Describe(T const& expected, T const& actual)
    {
      return "Expected: <" + Narrow(ToString(expected)) + "> Actual: <" + Narrow(ToString(actual)) + ">";
    }

    inline std::string SuiteName(char const* file, char const* className)
    {
      auto stem = std::string(file);
      if (auto const pos = stem.find_last_of("/\\"); pos != std::string::npos)
        stem.erase(0, pos + 1);

      if (auto const pos = stem.find('.'); pos != std::string::npos)
        stem.erase(pos);
      for (auto& ch : stem)
        if (!std::isalnum(static_cast<unsigned char>(ch)))
          ch = '_';

      return stem + "_" + className;
    }

    class TestCase : public ::testing::Test
    {
    public:
      using Body = void (*)();
      explicit TestCase(Body body) noexcept
      : m_body(body)
      {}

      void TestBody() override
      {
        try
        {
          m_body();
        }
        catch (AssertFailure const&)
        {}
      }

    private:
      Body m_body;
    };

    template<typename TClass, auto METHOD>
    void Run()
    {
      auto testObject = TClass{};
      (testObject.*METHOD)();
    }

    template<typename TClass, auto METHOD>
    bool Register(char const* methodName, char const* file, int line, bool isIgnored)
    {
      ::testing::RegisterTest(
        SuiteName(file, TClass::OrthoTreeTestClassName()).c_str(), methodName, nullptr, nullptr, file, line, [isIgnored]() -> ::testing::Test* {
          return new TestCase(isIgnored ? +[] { GTEST_SKIP() << "Ignored by TEST_IGNORE()"; } : &Run<TClass, METHOD>);
        });
      return true;
    }
  } // namespace Detail

  // Generic value printer; tests may add explicit specializations, as with CppUnitTest.
  template<typename Q>
  std::wstring ToString(Q const& value)
  {
    if constexpr (requires(std::wostream& os) { os << value; })
    {
      auto ss = std::wostringstream{};
      ss << value;
      return ss.str();
    }
    else if constexpr (requires(std::ostream& os) { os << value; })
    {
      auto ss = std::ostringstream{};
      ss << value;
      return Detail::Widen(ss.str());
    }
    else if constexpr (std::ranges::input_range<Q const>)
    {
      auto text = std::wstring(L"[");
      auto separator = L"";
      for (auto const& item : value)
      {
        text += separator + ToString(item);
        separator = L", ";
      }
      return text + L"]";
    }
    else
      return L"<unprintable>";
  }

  template<typename TClass, typename TName>
  class TestClass
  {
  public:
    using ThisClass = TClass;
    static constexpr char const* OrthoTreeTestClassName() noexcept { return TName::value; }
  };

  class Assert
  {
  public:
    template<typename T>
    static void AreEqual(
      T const& expected, T const& actual, wchar_t const* message = nullptr, std::source_location location = std::source_location::current())
    {
      if (!(expected == actual))
        Detail::Fail("Assert::AreEqual failed. " + Detail::Describe(expected, actual), message, location);
    }

    static void AreEqual(
      double expected, double actual, double tolerance, wchar_t const* message = nullptr, std::source_location location = std::source_location::current())
    {
      // Negated comparison, so NaN fails the assertion
      if (!(std::abs(expected - actual) <= tolerance))
        Detail::Fail("Assert::AreEqual failed. " + Detail::Describe(expected, actual), message, location);
    }

    static void AreEqual(
      float expected, float actual, float tolerance, wchar_t const* message = nullptr, std::source_location location = std::source_location::current())
    {
      AreEqual(double(expected), double(actual), double(tolerance), message, location);
    }

    static void AreEqual(
      char const* expected,
      char const* actual,
      bool ignoreCase = false,
      wchar_t const* message = nullptr,
      std::source_location location = std::source_location::current())
    {
      if (!AreStringsEqual(expected, actual, ignoreCase))
        Detail::Fail("Assert::AreEqual failed. Expected: <" + Detail::Quote(expected) + "> Actual: <" + Detail::Quote(actual) + ">", message, location);
    }

    static void AreEqual(
      wchar_t const* expected,
      wchar_t const* actual,
      bool ignoreCase = false,
      wchar_t const* message = nullptr,
      std::source_location location = std::source_location::current())
    {
      if (!AreStringsEqual(expected, actual, ignoreCase))
        Detail::Fail("Assert::AreEqual failed. Expected: <" + Detail::Narrow(expected) + "> Actual: <" + Detail::Narrow(actual) + ">", message, location);
    }

    template<typename T>
    static void AreNotEqual(
      T const& notExpected, T const& actual, wchar_t const* message = nullptr, std::source_location location = std::source_location::current())
    {
      if (notExpected == actual)
        Detail::Fail("Assert::AreNotEqual failed. Value: <" + Detail::Narrow(ToString(actual)) + ">", message, location);
    }

    static void AreNotEqual(
      double notExpected, double actual, double tolerance, wchar_t const* message = nullptr, std::source_location location = std::source_location::current())
    {
      if (std::abs(notExpected - actual) <= tolerance)
        Detail::Fail("Assert::AreNotEqual failed. Value: <" + Detail::Narrow(ToString(actual)) + ">", message, location);
    }

    static void IsTrue(bool condition, wchar_t const* message = nullptr, std::source_location location = std::source_location::current())
    {
      if (!condition)
        Detail::Fail("Assert::IsTrue failed.", message, location);
    }

    static void IsFalse(bool condition, wchar_t const* message = nullptr, std::source_location location = std::source_location::current())
    {
      if (condition)
        Detail::Fail("Assert::IsFalse failed.", message, location);
    }

    [[noreturn]] static void Fail(wchar_t const* message = nullptr, std::source_location location = std::source_location::current())
    {
      Detail::Fail("Assert::Fail.", message, location);
    }

  private:
    // nullptr equals only nullptr
    template<typename TChar>
    static bool AreStringsEqual(TChar const* lhsText, TChar const* rhsText, bool ignoreCase)
    {
      if (!lhsText || !rhsText)
        return lhsText == rhsText;

      auto const lhs = std::basic_string_view<TChar>(lhsText);
      auto const rhs = std::basic_string_view<TChar>(rhsText);
      if (!ignoreCase)
        return lhs == rhs;

      auto const lower = [](TChar ch) {
        return Detail::IsAscii(ch) ? static_cast<TChar>(std::tolower(static_cast<int>(Detail::CodeUnit(ch)))) : ch;
      };
      return std::ranges::equal(lhs, rhs, {}, lower, lower);
    }
  };

  class Logger
  {
  public:
    static void WriteMessage(char const* message) { std::cout << Detail::Quote(message); }
    static void WriteMessage(wchar_t const* message) { std::cout << Detail::Narrow(message); }
  };
} // namespace Microsoft::VisualStudio::CppUnitTestFramework

#define RETURN_WIDE_STRING(inputValue) \
  std::wstringstream _s;               \
  _s << inputValue;                    \
  return _s.str()

#define TEST_CLASS(className)                                                \
  struct className##_OrthoTreeTestClassName                                  \
  {                                                                          \
    static constexpr char const* value = #className;                         \
  };                                                                         \
  class className                                                            \
  : public ::Microsoft::VisualStudio::CppUnitTestFramework::TestClass<className, className##_OrthoTreeTestClassName>

// The registrar's constructor body is a complete-class context, so it may take the method's address.
#define TEST_METHOD(methodName)                                                                                                \
  struct methodName##_OrthoTreeRegistrar                                                                                       \
  {                                                                                                                            \
    methodName##_OrthoTreeRegistrar()                                                                                          \
    {                                                                                                                          \
      constexpr bool isIgnored = []<typename TClass>() {                                                                       \
        if constexpr (requires { TClass::methodName##_OrthoTreeAttributes::isIgnored; })                                       \
          return TClass::methodName##_OrthoTreeAttributes::isIgnored;                                                          \
        else                                                                                                                   \
          return false;                                                                                                        \
      }.template operator()<ThisClass>();                                                                                      \
      ::Microsoft::VisualStudio::CppUnitTestFramework::Detail::Register<ThisClass, &ThisClass::methodName>(                    \
        #methodName, __FILE__, __LINE__, isIgnored);                                                                           \
    }                                                                                                                          \
  };                                                                                                                           \
  static inline methodName##_OrthoTreeRegistrar methodName##_orthoTreeRegistrar{};                                             \
                                                                                                                               \
public:                                                                                                                        \
  void methodName()

#define BEGIN_TEST_METHOD_ATTRIBUTE(methodName) \
  struct methodName##_OrthoTreeAttributes       \
  {                                             \
    static constexpr bool isIgnored = false
#define TEST_IGNORE() || true
#define END_TEST_METHOD_ATTRIBUTE() \
  ;                                 \
  }                                 \
  ;
