#include "print.h"

#include <iostream>
#include <sstream>
#include <iomanip>
#include <filesystem>

#include "test.h"
#include "abbey\print.h"
#include "abbey\error.h"

namespace {

using abbey::LocalizableMessage;
using abbey::Locale;
using abbey::SystemError;
using abbey::MakePrintable;

int RunPrintSystem0(int argc, const char *argv[]) {
    BEGIN_TEST("system0");

    std::stringstream buf;
    LocalizableMessage("test.message_id").Localize(Locale::SYSTEM(), buf);
    EXPECT(buf.str(), "\"test.message_id.0\"");
    return 0;
}

int RunPrintSystem2(int argc, const char *argv[]) {
    BEGIN_TEST("system2");

    std::stringstream buf;
    LocalizableMessage("test.message_id")
        .WithInt(10).WithInt(20)
        .Localize(Locale::SYSTEM(), buf);
    EXPECT(buf.str(), "\"test.message_id.2\" {10} {20}");
    return 0;
}

int RunPrintSystemInt(int argc, const char *argv[]) {
    BEGIN_TEST("system_int");

    std::stringstream buf;
    LocalizableMessage("test.message_id")
        .WithInt(10)
        .Localize(Locale::SYSTEM(), buf);
    EXPECT(buf.str(), "\"test.message_id.1\" {10}");
    return 0;
}

int RunPrintSystemReal(int argc, const char *argv[]) {
    BEGIN_TEST("system_real");

    std::stringstream buf;
    LocalizableMessage("test.message_id")
        .WithReal(10.4, 0, false)
        .Localize(Locale::SYSTEM(), buf);
    EXPECT(buf.str(), "\"test.message_id.1\" {10}");
    return 0;
}

int RunPrintSystemDecimal(int argc, const char *argv[]) {
    BEGIN_TEST("system_decimal");

    std::stringstream buf;
    LocalizableMessage("test.message_id")
        .WithReal(10.4, 2, false)
        .Localize(Locale::SYSTEM(), buf);
    EXPECT(buf.str(), "\"test.message_id.1\" {10.40}");
    return 0;
}

int RunPrintSystemScientific(int argc, const char *argv[]) {
    BEGIN_TEST("system_scientific");

    std::stringstream buf;
    LocalizableMessage("test.message_id")
        .WithReal(10.46, 2, true)
        .Localize(Locale::SYSTEM(), buf);

    // C++ implementations do not agree on how to write the exponent in scientific notation,
    // so check for whatever the current implementation uses.
    std::stringstream expected;
    expected << "\"test.message_id.1\" {" << std::scientific << std::setprecision(2) << 10.5 << "}";
    
    EXPECT(buf.str(), expected.str());
    return 0;
}

int RunPrintSystemString(int argc, const char *argv[]) {
    BEGIN_TEST("system_string");

    std::stringstream buf;
    LocalizableMessage("test.message_id")
        .WithSystemString("my_test_file.txt")
        .Localize(Locale::SYSTEM(), buf);
    EXPECT(buf.str(), "\"test.message_id.1\" {\"my_test_file.txt\"}");
    return 0;
}

int RunPrintSystemMessage(int argc, const char *argv[]) {
    BEGIN_TEST("system_message");

    std::stringstream buf;
    LocalizableMessage("test.message_id")
        .WithArg(abbey::MakePrintable(
            LocalizableMessage("inner_message_id")))
        .Localize(Locale::SYSTEM(), buf);
    EXPECT(buf.str(), "\"test.message_id.1\" {\"inner_message_id.0\"}");
    return 0;
}

int RunPrintDebug(int argc, const char *argv[]) {
    BEGIN_TEST("debug");

    std::stringstream buf;
    MakeDebugable(
        LocalizableMessage("test.message_id")
            .WithInt(10))
        .Debug("----", "", buf);
    EXPECT(buf.str(), "\"test.message_id.1\" {10}");
    return 0;
}

int RunStringTableLoad(int argc, const char *argv[]) {
    BEGIN_TEST("strings_load");
    std::filesystem::path test_file_dir = std::filesystem::current_path()
        .parent_path().parent_path()
        .append("test").append("print_files");

    try {
        LocalizableMessage jack("jack");
        LocalizableMessage jill("jill");
        LocalizableMessage hello("hello");
        hello.WithArg(MakePrintable(jack));
        LocalizableMessage jump("jump");
        jump.WithArg(MakePrintable(jill)).WithArg(MakePrintable(jack));

        abbey::LoadUserMessages((test_file_dir / "en_US.str").string(), false, nullptr);
        abbey::LoadUserMessages((test_file_dir / "de_DE.str").string(), false, nullptr);
        abbey::LoadUserMessages((test_file_dir / "fr_FR.str").string(), false, nullptr);
        abbey::LoadUserMessages((test_file_dir / "zh_CN.str").string(), false, nullptr);

        Locale en = {"en_US.UTF-8"};
        Locale fr = {"fr_FR.UTF-8"};
        Locale de = {"de_DE.UTF-8"};
        Locale zh = {"zh_CN.UTF-8"};
        const Locale& sys = Locale::SYSTEM();

        std::stringstream hello_en;
        hello.Localize(en, hello_en);
        EXPECT(hello_en.str(), "Jack said, \"Hello World!\"");
        std::stringstream hello_zh;
        hello.Localize(zh, hello_zh);
        EXPECT(hello_zh.str(), "杰克说：“你好，世界！”");
        std::stringstream jump_de;
        jump.Localize(de, jump_de);
        EXPECT(jump_de.str(), "Grete ist über Hans gesprungen.");
        std::stringstream jump_fr;
        jump.Localize(fr, jump_fr);
        EXPECT(jump_fr.str(), "Jacqueline a sauté par-dessus Jacques.");
        std::stringstream jump_system;
        jump.Localize(sys, jump_system);
        EXPECT(jump_system.str(), "\"jump.2\" {\"jill.0\"} {\"jack.0\"}");
    } catch (const SystemError& e) {
        std::cerr << abbey::MakeDebugable(e) << "\n";
        return 1;
    } catch (...) {
        std::cerr << "Caught unexpected error.\n";
        return 1;
    }

    return 0;
}

int RunStringTableNoCount(int argc, const char *argv[]) {
    BEGIN_TEST("strings_no_count");

    const char* const input = R"("en_US.UTF-8"
"jack" "Jack"
"jump.2" "{0} jumped over {1}."
)";
    std::istringstream input1(input);
    std::istringstream input2(input);

    std::stringstream debug;
    abbey::LoadUserMessages(input1, true, &debug);
    EXPECT(debug.str().size() > 0, true);

    bool caught_exception = false;

    try {
        abbey::LoadUserMessages(input2, false, nullptr);
    } catch (const SystemError& e) {
        std::cerr << MakeDebugable(e) << "\n";
        caught_exception = true;
    }

    EXPECT(caught_exception, true);
    return 0;
}

int RunStringTableBadCount(int argc, const char *argv[]) {
    BEGIN_TEST("strings_bad_count");

    const char* const input = R"("en_US.UTF-8"
"jack.0a" "Jack"
"jump.2" "{0} jumped over {1}."
)";
    std::istringstream input1(input);
    std::istringstream input2(input);

    std::stringstream debug;
    abbey::LoadUserMessages(input1, true, &debug);
    EXPECT(debug.str().size() > 0, true);

    bool caught_exception = false;

    try {
        abbey::LoadUserMessages(input2, false, nullptr);
    } catch (const SystemError& e) {
        std::cerr << MakeDebugable(e) << "\n";
        caught_exception = true;
    }

    EXPECT(caught_exception, true);
    return 0;
}

int RunStringTableBadPlaceholder(int argc, const char *argv[]) {
    BEGIN_TEST("strings_bad_placeholder");

    const char* const input = R"("en_US.UTF-8"
"jump.2" "{0] jumped over {1}."
"jack.0" "Jack"
)";
    std::istringstream input1(input);
    std::istringstream input2(input);

    std::stringstream debug;
    abbey::LoadUserMessages(input1, true, &debug);
    EXPECT(debug.str().size() > 0, true);

    bool caught_exception = false;

    try {
        abbey::LoadUserMessages(input2, false, nullptr);
    } catch (const SystemError& e) {
        std::cerr << MakeDebugable(e) << "\n";
        caught_exception = true;
    }

    EXPECT(caught_exception, true);
    return 0;
}

int RunStringTableBadNumber(int argc, const char *argv[]) {
    BEGIN_TEST("strings_bad_number");

    const char* const input = R"("en_US.UTF-8"
"jump.2" "{0]} jumped over {1}."
"jack.0" "Jack"
)";
    std::istringstream input1(input);
    std::istringstream input2(input);

    std::stringstream debug;
    abbey::LoadUserMessages(input1, true, &debug);
    EXPECT(debug.str().size() > 0, true);

    bool caught_exception = false;

    try {
        abbey::LoadUserMessages(input2, false, nullptr);
    } catch (const SystemError& e) {
        std::cerr << MakeDebugable(e) << "\n";
        caught_exception = true;
    }

    EXPECT(caught_exception, true);
    return 0;
}

int RunStringTableNegativeNumber(int argc, const char *argv[]) {
    BEGIN_TEST("strings_negative_number");

    const char* const input = R"("en_US.UTF-8"
"jump.2" "{-1} jumped over {1}."
"jack.0" "Jack"
)";
    std::istringstream input1(input);
    std::istringstream input2(input);

    std::stringstream debug;
    abbey::LoadUserMessages(input1, true, &debug);
    EXPECT(debug.str().size() > 0, true);

    bool caught_exception = false;

    try {
        abbey::LoadUserMessages(input2, false, nullptr);
    } catch (const SystemError& e) {
        std::cerr << MakeDebugable(e) << "\n";
        caught_exception = true;
    }

    EXPECT(caught_exception, true);
    return 0;
}

int RunStringTableLargeNumber(int argc, const char *argv[]) {
    BEGIN_TEST("strings_large_number");

    const char* const input = R"("en_US.UTF-8"
"jump.2" "{1} jumped over {2}."
"jack.0" "Jack"
)";
    std::istringstream input1(input);
    std::istringstream input2(input);

    std::stringstream debug;
    abbey::LoadUserMessages(input1, true, &debug);
    EXPECT(debug.str().size() > 0, true);

    bool caught_exception = false;

    try {
        abbey::LoadUserMessages(input2, false, nullptr);
    } catch (const SystemError& e) {
        std::cerr << MakeDebugable(e) << "\n";
        caught_exception = true;
    }

    EXPECT(caught_exception, true);
    return 0;
}

int RunStringTableDuplicateNumber(int argc, const char *argv[]) {
    BEGIN_TEST("strings_duplicate_number");

    const char* const input = R"("en_US.UTF-8"
"jump.2" "{1} jumped over {1}."
"jack.0" "Jack"
)";
    std::istringstream input1(input);
    std::istringstream input2(input);

    std::stringstream debug;
    abbey::LoadUserMessages(input1, true, &debug);
    EXPECT(debug.str().size() > 0, true);

    bool caught_exception = false;

    try {
        abbey::LoadUserMessages(input2, false, nullptr);
    } catch (const SystemError& e) {
        std::cerr << MakeDebugable(e) << "\n";
        caught_exception = true;
    }

    EXPECT(caught_exception, true);
    return 0;
}

int RunStringTableValidate(int argc, const char *argv[]) {
    BEGIN_TEST("strings_validate");
    std::filesystem::path test_file_dir = std::filesystem::current_path()
        .parent_path().parent_path()
        .append("test").append("print_files");

    try {
        abbey::LoadUserMessages((test_file_dir / "en_US.str").string(), false, nullptr);
        abbey::LoadUserMessages((test_file_dir / "de_DE.str").string(), false, nullptr);
        abbey::LoadUserMessages((test_file_dir / "fr_FR.str").string(), false, nullptr);
        abbey::LoadUserMessages((test_file_dir / "zh_CN.str").string(), false, nullptr);

        Locale en = {"en_US.UTF-8"};

        EXPECT(ValidateUserMessages(en, std::cerr), true);
    } catch (const SystemError& e) {
        std::cerr << abbey::MakeDebugable(e) << "\n";
        return 1;
    } catch (...) {
        std::cerr << "Caught unexpected error.\n";
        return 1;
    }

    return 0;
}

int RunStringTableFailValidate(int argc, const char *argv[]) {
    BEGIN_TEST("strings_fail_validate");
    std::filesystem::path test_file_dir = std::filesystem::current_path()
        .parent_path().parent_path()
        .append("test").append("print_files");

    const char* const input = R"("en_US.UTF-8"
"jack.0" "Jack"
"hello.1" "{0} said, \"Hello World!\""
"fox.0" "The quick brown fox jumped over the white rabbit."
"fox.2" "The quick brown {1} jumped over {0}."
"jump.2" "{0} jumped over {1}."
)";
    std::istringstream input1(input);

    try {
        abbey::LoadUserMessages((test_file_dir / "fr_FR.str").string(), false, nullptr);
        abbey::LoadUserMessages(input1, false, nullptr);

        Locale en = {"en_US.UTF-8"};

        std::stringstream debug;
        EXPECT(ValidateUserMessages(en, debug), false);
        EXPECT(debug.str(), R"(validating string table for 'fr_FR.UTF-8'.
String table for 'fr_FR.UTF-8' (size 6) is larger than for 'en_US.UTF-8' (size 5).
String table contains extra message 'fox.1'.
String table contains extra message 'jill.0'.
String table is missing message 'fox.2'.
)")
    } catch (const SystemError& e) {
        std::cerr << abbey::MakeDebugable(e) << "\n";
        return 1;
    } catch (...) {
        std::cerr << "Caught unexpected error.\n";
        return 1;
    }

    return 0;
}

} // namespace

int RunPrintTests(int argc, const char *argv[]) {
    BEGIN_SUITE("print");

    int result = 0;

    result = RunPrintSystem0(argc, argv) == 0 ? result : 1;
    result = RunPrintSystem2(argc, argv) == 0 ? result : 1;
    result = RunPrintSystemInt(argc, argv) == 0 ? result : 1;
    result = RunPrintSystemReal(argc, argv) == 0 ? result : 1;
    result = RunPrintSystemDecimal(argc, argv) == 0 ? result : 1;
    result = RunPrintSystemScientific(argc, argv) == 0 ? result : 1;
    result = RunPrintSystemString(argc, argv) == 0 ? result : 1;
    result = RunPrintSystemMessage(argc, argv) == 0 ? result : 1;
    result = RunPrintDebug(argc, argv) == 0 ? result : 1;

    result = RunStringTableLoad(argc, argv) == 0 ? result: 1;
    // Loading failures
    result = RunStringTableNoCount(argc, argv) == 0 ? result: 1;
    result = RunStringTableBadCount(argc, argv) == 0 ? result: 1;
    result = RunStringTableBadPlaceholder(argc, argv) == 0 ? result: 1;
    result = RunStringTableBadNumber(argc, argv) == 0 ? result: 1;
    result = RunStringTableNegativeNumber(argc, argv) == 0 ? result: 1;
    result = RunStringTableLargeNumber(argc, argv) == 0 ? result: 1;
    result = RunStringTableDuplicateNumber(argc, argv) == 0 ? result: 1;
    // Validation
    result = RunStringTableValidate(argc, argv) == 0 ? result: 1;
    result = RunStringTableFailValidate(argc, argv) == 0 ? result: 1;

    return result;
}