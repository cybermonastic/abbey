#include "abbey/print.h"

#include <iostream>
#include <sstream>
#include <unordered_map>
#include <locale>
#include <iomanip>
#include <optional>
#include <set>
#include <fstream>
#include <ranges>
#include <algorithm>

#include "abbey/error.h"
#include "abbey/tokens.h"

namespace abbey {

namespace {

struct Span {
    size_t start;
    size_t end;
    std::optional<size_t> argument_id;

    std::string_view Text(const std::string_view original) const {
        return original.substr(start, end - start);
    }
};

struct MessageInfo {
    std::string message; // original owned text.
    std::vector<Span> spans;
};

struct LocaleInfo {
    std::string name;
    std::locale c_locale;
    // key is "<message_id>.<arg_count>".
    std::unordered_map<std::string, MessageInfo> messages;
};

class LocaleInfoSerialization {
private:
    size_t ns;
    bool ignore_failures;
    std::ostream& errors;

    MessageInfo ParseMessageInfo(std::string_view msg_id, std::string msg_str, size_t arg_count) {
        MessageInfo result;
        result.message = msg_str;
        std::string_view view = result.message;

        try {
            std::set<size_t> argument_ids;
            size_t begin_span = 0;
            size_t end_span = view.find("{");
            while (end_span != std::string::npos) {
                // Text span
                if (begin_span != end_span) {
                    result.spans.push_back({begin_span, end_span, std::nullopt});
                }

                // Argument span
                begin_span = end_span;
                end_span = view.find("}", begin_span);
                if (end_span == std::string::npos) {
                    std::stringstream error_msg;
                    error_msg << "Failed to parse message argument in '" << view << "' at offset " << begin_span << " for message id '" << msg_id << "'";
                    THROW_SYSTEM_ERROR(error_msg.str());
                }
                ++end_span;
                result.spans.push_back({begin_span, end_span, std::nullopt});

                // parse the number of the argument.
                std::string arg_number_text = std::string(view.substr(begin_span + 1, end_span - begin_span - 2));
                try {
                    size_t end;
                    long arg_num = std::stol(arg_number_text, &end);
                    if (end != arg_number_text.size()) {
                        std::stringstream message;
                        message << "Failed to parse argument number '" << arg_number_text << "' for message id '" << msg_id << "'";
                        THROW_SYSTEM_ERROR(message.str());
                    }
                    // Check number is within valid range and not a duplicate
                    if (arg_num < 0 || arg_num >= arg_count) {
                        std::stringstream message;
                        message << "Argument number '" << arg_num << "' is out of the range 0 - " << arg_count << " for message id '" << msg_id << "'";;
                        THROW_SYSTEM_ERROR(message.str());
                    }
                    if (argument_ids.find(arg_num) != argument_ids.end()) {
                        std::stringstream message;
                        message << "Argument number '" << arg_num << "' is duplicated for message id '" << msg_id << "'";;
                        THROW_SYSTEM_ERROR(message.str());
                    }
                    argument_ids.insert(arg_num);
                    result.spans.back().argument_id = arg_num;
                } catch (const std::invalid_argument&) {
                    std::stringstream message;
                    message << "Failed to parse argument number '" << arg_number_text << "' for message id '" << msg_id << "'";;
                    THROW_SYSTEM_ERROR(message.str());
                } catch (const std::out_of_range&) {
                    std::stringstream message;
                    message << "Number out of representable range: '" << arg_number_text << "' for message id '" << msg_id << "'";;
                    THROW_SYSTEM_ERROR(message.str());
                }
                begin_span = end_span;
                end_span = view.find("{", begin_span);
            }
            if (begin_span != view.size()) {
                // Final text span
                result.spans.push_back({begin_span, result.message.size(), std::nullopt});
            }
        } catch (const SystemError& e) {
            if (!ignore_failures) throw e;
            errors << MakeDebugable(e) << "\n";
            result.spans.clear();
            result.spans.push_back({0, view.size(), std::nullopt});
        }
        return result;
    }

    size_t GetArgCount(std::string_view msg_id) {
        try {
            size_t arg_pos = msg_id.rfind(".");
            if (arg_pos == std::string::npos) {
                std::stringstream message;
                message << "No argument count found for message id '" << msg_id << "'";
                THROW_SYSTEM_ERROR(message.str());
            }
            // omit the '.'
            std::string arg_str = std::string(msg_id.substr(arg_pos + 1, msg_id.size() - (arg_pos + 1)));
            long value = 0;
            try {
                size_t arg_end;
                value = std::stol(arg_str, &arg_end);
                if (arg_end != arg_str.size() || value < 0) {
                    std::stringstream message;
                    message << "Failed to parse message arg count '" << arg_str << "'";
                    THROW_SYSTEM_ERROR(message.str());
                }
            } catch (const std::invalid_argument&) {
                std::stringstream message;
                message << "Failed to parse argument number '" << arg_str << "' attached to message id '" << msg_id << "'";
                THROW_SYSTEM_ERROR(message.str());
            } catch (const std::out_of_range&) {
                std::stringstream message;
                message << "Number out of representable range: '" << arg_str << "' attached to message id '" << msg_id << "'";
                THROW_SYSTEM_ERROR(message.str());
            }
            return value;
        } catch (const SystemError& e) {
            if (!ignore_failures) throw e;
            errors << MakeDebugable(e) << "\n";
            return 0;
        }
    }
public:
    LocaleInfoSerialization(SymbolMap& symbol_map, bool ignore_failures, std::ostream* debug) 
    : ignore_failures(ignore_failures)
    , errors(debug == nullptr ? std::cerr : *debug)
    {
        ns = symbol_map.DeclareNamespace();
        symbol_map.CommitRegistrations();
    }

    LocaleInfo Deserialize(TextTokenReader& in) {
        in.SetValueReader(true);
        std::string locale_token = in.NextToken(ns, TokenType::STRING).ConsumeString();
        
        LocaleInfo result;
        result.name = locale_token;
        try {
            result.c_locale = std::locale(locale_token);
        } catch (std::runtime_error) {
            std::stringstream error_msg;
            error_msg << "Host system does not recognize locale '" << locale_token << "'";
            THROW_SYSTEM_ERROR(error_msg.str());
        }

        while (in.HasMore()) {
            std::string id_str = in.NextToken(ns, TokenType::STRING).ConsumeString();
            size_t arg_count = GetArgCount(id_str);
            result.messages[std::move(id_str)] = ParseMessageInfo(id_str, in.NextToken(ns, TokenType::STRING).ConsumeString(), arg_count);
        }

        return result;
    }
};

struct LocalizationOwner {
    std::unordered_map<std::string, LocaleInfo> locale_infos;

    LocaleInfo &GetLocaleInfo(const Locale& locale) {
        auto itr = locale_infos.find(locale.id);
        if (itr != locale_infos.end()) {
            return itr->second;
        }
        if (locale.id == Locale::SYSTEM().id) {
            locale_infos[locale.id].c_locale = std::locale::classic();
        } else {
            locale_infos[locale.id].c_locale = std::locale(locale.id);
        }
        
        return locale_infos.find(locale.id)->second; 
    }
};

LocalizationOwner& GetMutableSingletonLocalizationOwner() {
    static LocalizationOwner singleton;
    return singleton;
}

const LocaleInfo& GetLocale(const Locale& locale) {
    return GetMutableSingletonLocalizationOwner().GetLocaleInfo(locale);
}

struct LocalizableInteger : public Localizable {
    long value;
    LocalizableInteger(long value) : value(value) {}

    std::ostream& Localize(const Locale&, std::ostream& out) const override {
        // Assume caller has set the locale.
        return out << value;
    }

    std::unique_ptr<Localizable> Clone() const override {
        return std::make_unique<LocalizableInteger>(value);
    }
};

struct LocalizableReal : public Localizable {
    double value;
    int precision;
    bool scientific;

    LocalizableReal(double value, int precision, bool scientific) : value(value), precision(precision), scientific(scientific) {}

    std::ostream& Localize(const Locale&, std::ostream& out) const override {
        // Assume caller has set the locale.
        if (scientific) {
            out << std::scientific << std::showpoint << std::setprecision(precision);
        } else if (precision > 0) {
            out << std::fixed << std::showpoint << std::setprecision(precision);
        } else {
            out << std::fixed << std::setprecision(precision);
        }
        return out << value;
    }

    std::unique_ptr<Localizable> Clone() const override {
        return std::make_unique<LocalizableReal>(value, precision, scientific);
    }
};

// Helper for ensuring locales are reset correctly.
struct SetLocale {
private:
    std::locale original;
    std::ostream& out;
public:
    SetLocale(std::ostream& out, std::locale locale) : original(out.imbue(locale)), out(out) {}
    ~SetLocale() { out.imbue(original); }
};

struct SystemString : public Localizable {
    std::string value;
    SystemString(std::string_view value) : value(value) {}

    std::ostream& Localize(const Locale&, std::ostream& out) const override {
        SetLocale set_locale(out, std::locale::classic());
        out << "\"" << value << "\"";
        return out;
    }
    std::unique_ptr<Localizable> Clone() const override {
        return std::make_unique<SystemString>(value);
    }
};

std::string GetMessageKey(std::string_view message_id, size_t arg_count) {
    std::string result(message_id);
    result.reserve(message_id.size() + 3);
    result +=  "." + std::to_string(arg_count);
    return result;
}

}  // namespace

const Locale& Locale::SYSTEM() {
    static Locale system("C");
    return system;
}
  
void LoadUserMessages(std::istream& input, bool ignore_failures, std::ostream* debug) {
    SymbolMap symbol_map;
    LocaleInfoSerialization deserializer(symbol_map, ignore_failures, debug);

    TextTokenReader reader(symbol_map, input);
    LocaleInfo info = deserializer.Deserialize(reader);

    LocalizationOwner& owner = GetMutableSingletonLocalizationOwner();
    owner.locale_infos[info.name] = std::move(info);
}

void LoadUserMessages(std::string_view filename, bool ignore_failures, std::ostream* debug) {
    std::string filename_str(filename);
    std::ifstream input;

    try {
        try {
            input.open(filename_str);
        } catch (const std::exception& e) {
            std::stringstream msg;
            msg << "Failed to open file '" << filename_str << "': " << e.what();
            THROW_SYSTEM_ERROR(msg.str());
        }
        LoadUserMessages(input, ignore_failures, debug);
    } catch (const SystemError& e) {
        std::stringstream msg;
        msg << "Failed to load string table '" << filename_str << "'";
        THROW_SYSTEM_ERROR_BECAUSE(msg.str(), e);
    }
}

bool ValidateUserMessages(const Locale& reference, std::ostream& debug) {
    const LocaleInfo& reference_info = GetLocale(reference);
    const LocalizationOwner& owner = GetMutableSingletonLocalizationOwner();

    bool valid = true;

    for (const auto& [id, info] : owner.locale_infos) {
        if (id == reference.id || id == Locale::SYSTEM().id) continue;

        debug << "validating string table for '" << info.name << "'.\n";

        if (reference_info.messages.size() < info.messages.size()) {
            debug << "String table for '" << info.name << "' (size " << info.messages.size() 
                << ") is larger than for '" << reference_info.name << "' (size " << reference_info.messages.size() << ").\n";
            valid = false;
        }

        std::vector<std::string> extra_messages;
        for (const auto& message_id : std::views::keys(info.messages)) {
            if (reference_info.messages.find(message_id) == reference_info.messages.end()) {
                extra_messages.push_back(message_id);
            }
        }
        if (!extra_messages.empty()) {
            valid = false;
            std::sort(extra_messages.begin(), extra_messages.end());
            
            for (const auto& message_id : extra_messages) {
                debug << "String table contains extra message '" << message_id << "'.\n";
            }
        }

        if (reference_info.messages.size() > info.messages.size()) {
            debug << "String table for '" << info.name << "' (size " << info.messages.size() 
                << ") is smaller than for '" << reference_info.name << "' (size " << reference_info.messages.size() << ").\n";
            valid = false;
        }

        std::vector<std::string> missing_messages;
        for (const auto& message_id : std::views::keys(reference_info.messages)) {
            if (info.messages.find(message_id) == info.messages.end()) {
                missing_messages.push_back(message_id);
            }
        }
        if (!missing_messages.empty()) {
            valid = false;
            std::sort(missing_messages.begin(), missing_messages.end());
            
            for (const auto& message_id : missing_messages) {
                debug << "String table is missing message '" << message_id << "'.\n";
            }
        }
    }

    return valid;
}

LocalizableMessage& LocalizableMessage::WithArg(const Printable& arg) {
    args.push_back(arg.Print());
    return *this;
}

LocalizableMessage& LocalizableMessage::WithInt(long value) {
    args.push_back(std::make_unique<LocalizableInteger>(value));
    return *this;
}

LocalizableMessage& LocalizableMessage::WithReal(double value, int precision, bool scientific){
    args.push_back(std::make_unique<LocalizableReal>(value, precision, scientific));
    return *this;
}

LocalizableMessage& LocalizableMessage::WithSystemString(std::string_view str) {
    args.push_back(std::make_unique<SystemString>(str));
    return *this;
}

// Don't use a message string and append arguments at the end. Do localize the arguments.
std::ostream& LocalizableMessage::LocalizeWithoutMessageString(const Locale& locale, std::ostream& out) const {
    {
        SetLocale set_locale(out, std::locale::classic());
        out << "\"" << GetMessageKey(message_id, args.size()) << "\"";
    }
    for (const auto& arg : args) {
        out << " {";
        arg->Localize(locale, out);
        out << "}";
    }
    return out;
}

std::ostream& LocalizableMessage::Localize(const Locale& locale, std::ostream& out) const {
    const LocaleInfo& info = GetLocale(locale);
    SetLocale set_locale(out, info.c_locale);

    if (locale.id == Locale::SYSTEM().id) {
        return LocalizeWithoutMessageString(locale, out);
    }

    auto found = info.messages.find(GetMessageKey(message_id, args.size()));
    if (found == info.messages.end()) {
        return LocalizeWithoutMessageString(locale, out);
    }

    const MessageInfo& message_info = found->second;
    for (const auto& span : message_info.spans) {
        if (span.argument_id != std::nullopt && *span.argument_id < args.size()) {
            args[*span.argument_id]->Localize(locale, out);
            continue;
        }
        out << span.Text(message_info.message);
    }

    return out;
}

std::unique_ptr<Localizable> LocalizableMessage::Clone() const {
    auto clone = std::make_unique<LocalizableMessage>(message_id);
    clone->args.reserve(args.size());
    for (auto& arg : args) {
        clone->args.push_back(arg->Clone());
    }
    return clone;
}

} // namespace abbey