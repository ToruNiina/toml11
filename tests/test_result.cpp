#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

#include <toml11/result.hpp>

TEST_CASE("testing constructor")
{
    {
        auto s = toml::ok(42);
        toml::result<int, std::string> result(s);
        CHECK(!!result);
        CHECK(result.is_ok());
        CHECK(!result.is_err());
        CHECK(result.unwrap() == 42);
    }
    {
        const auto s = toml::ok(42);
        toml::result<int, std::string> result(s);
        CHECK(!!result);
        CHECK(result.is_ok());
        CHECK(!result.is_err());
        CHECK(result.unwrap() == 42);
    }
    {
        toml::result<int, std::string> result(toml::ok(42));
        CHECK(!!result);
        CHECK(result.is_ok());
        CHECK(!result.is_err());
        CHECK(result.unwrap() == 42);
    }

    {
        auto f = toml::err("foobar");
        toml::result<int, std::string> result(f);
        CHECK(!result);
        CHECK(!result.is_ok());
        CHECK(result.is_err());
        CHECK(result.unwrap_err() == "foobar");
    }
    {
        const auto f = toml::err("foobar");
        toml::result<int, std::string> result(f);
        CHECK(!result);
        CHECK(!result.is_ok());
        CHECK(result.is_err());
        CHECK(result.unwrap_err() == "foobar");
    }
    {
        toml::result<int, std::string> result(toml::err("foobar"));
        CHECK(!result);
        CHECK(!result.is_ok());
        CHECK(result.is_err());
        CHECK(result.unwrap_err() == "foobar");
    }
}

TEST_CASE("testing assignment op")
{
    {
        toml::result<int, std::string> result(toml::err("foobar"));
        result = toml::ok(42);
        CHECK(!!result);
        CHECK(result.is_ok());
        CHECK(!result.is_err());
        CHECK(result.unwrap() == 42);
    }
    {
        toml::result<int, std::string> result(toml::err("foobar"));
        auto s = toml::ok(42);
        result = s;
        CHECK(!!result);
        CHECK(result.is_ok());
        CHECK(!result.is_err());
        CHECK(result.unwrap() == 42);
    }
    {
        toml::result<int, std::string> result(toml::err("foobar"));
        const auto s = toml::ok(42);
        result = s;
        CHECK(!!result);
        CHECK(result.is_ok());
        CHECK(!result.is_err());
        CHECK(result.unwrap() == 42);
    }
    {
        toml::result<int, std::string> result(toml::err("foobar"));
        result = toml::err("hoge");
        CHECK(!result);
        CHECK(!result.is_ok());
        CHECK(result.is_err());
        CHECK(result.unwrap_err() == "hoge");
    }
    {
        toml::result<int, std::string> result(toml::err("foobar"));
        auto f = toml::err("hoge");
        result = f;
        CHECK(!result);
        CHECK(!result.is_ok());
        CHECK(result.is_err());
        CHECK(result.unwrap_err() == "hoge");
    }
    {
        toml::result<int, std::string> result(toml::err("foobar"));
        const auto f = toml::err("hoge");
        result = f;
        CHECK(!result);
        CHECK(!result.is_ok());
        CHECK(result.is_err());
        CHECK(result.unwrap_err() == "hoge");
    }
}

TEST_CASE("testing result<reference_wrapper>")
{
    {
        int a = 42;

        toml::result<std::reference_wrapper<int>, std::string> result(toml::ok(std::ref(a)));
        CHECK_UNARY(result);
        CHECK_UNARY(result.is_ok());
        CHECK_UNARY_FALSE(result.is_err());

        CHECK_EQ(result.unwrap(), 42);
        CHECK_EQ(a, 42);

        result.unwrap() = 6 * 9;

        CHECK_EQ(result.unwrap(), 6*9);
        CHECK_EQ(a, 6*9);
    }

    {
        std::string b = "foo";

        toml::result<int, std::reference_wrapper<std::string>> result(toml::err(std::ref(b)));
        CHECK_UNARY_FALSE(result);
        CHECK_UNARY_FALSE(result.is_ok());
        CHECK_UNARY(result.is_err());

        CHECK_EQ(result.unwrap_err(), "foo");
        CHECK_EQ(b, "foo");

        result.unwrap_err() = "foobar";

        CHECK_EQ(result.unwrap_err(), "foobar");
        CHECK_EQ(b, "foobar");
    }
}

namespace
{
struct throwing_value
{
    static int& live_count() noexcept
    {
        static int n = 0;
        return n;
    }
    static bool& throw_on_copy() noexcept
    {
        static bool f = false;
        return f;
    }
    static bool& throw_on_move() noexcept
    {
        static bool f = false;
        return f;
    }

    int val;

    explicit throwing_value(int v): val(v) {++live_count();}
    throwing_value(const throwing_value& other): val(other.val)
    {
        if(throw_on_copy())
        {
            throw std::runtime_error("copy failed");
        }
        ++live_count();
    }
    throwing_value(throwing_value&& other): val(other.val)
    {
        if(throw_on_move())
        {
            throw std::runtime_error("move failed");
        }
        ++live_count();
    }
    throwing_value& operator=(const throwing_value&) = delete;
    throwing_value& operator=(throwing_value&&)      = delete;
    ~throwing_value() noexcept {--live_count();}
};
} // namespace

TEST_CASE("testing assignment exception safety")
{
    throwing_value::live_count()    = 0;
    throwing_value::throw_on_copy() = false;
    throwing_value::throw_on_move() = false;

    {
        toml::result<throwing_value, int> dst = toml::ok(throwing_value(1));
        toml::result<throwing_value, int> src = toml::ok(throwing_value(2));
        throwing_value::throw_on_copy() = true;
        CHECK_THROWS_AS(dst = src, std::runtime_error);
        throwing_value::throw_on_copy() = false;
        CHECK(dst.is_ok());
        CHECK(dst.unwrap().val == 1);
    }
    CHECK(throwing_value::live_count() == 0);

    {
        toml::result<throwing_value, int> dst = toml::ok(throwing_value(10));
        toml::result<throwing_value, int> src = toml::ok(throwing_value(20));
        throwing_value::throw_on_move() = true;
        CHECK_THROWS_AS(dst = std::move(src), std::runtime_error);
        throwing_value::throw_on_move() = false;
        CHECK(!dst.is_ok());
        CHECK(!dst.is_err());
    }
    CHECK(throwing_value::live_count() == 0);
}
