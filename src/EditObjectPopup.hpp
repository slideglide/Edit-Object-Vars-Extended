#pragma once

#include <Geode/binding/GameObject.hpp>
#include <Geode/ui/Button.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/utils/cocos.hpp>
#include <Geode/utils/function.hpp>
#include <Geode/utils/general.hpp>

#include <fmt/format.h>

#include <array>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

enum class VarPage {
    Transform,
    RelativeScale,
    ObjectString,
};

constexpr int kPageCount = static_cast<int>(VarPage::ObjectString) + 1;

struct VarEntry {
    std::string_view title;
    geode::CommonFilter filter = geode::CommonFilter::Float;
    geode::Function<std::string(GameObject*)> read;
    geode::Function<bool(GameObject*, std::string)> write;

    VarEntry(
        std::string_view title,
        geode::CommonFilter filter,
        geode::Function<std::string(GameObject*)> read,
        geode::Function<bool(GameObject*, std::string)> write
    )
        : title(title), filter(filter), read(std::move(read)), write(std::move(write)) {}
};

struct PageRegistry {
    std::array<std::vector<VarEntry>, kPageCount> m_vars;

    template <typename T, typename OwnerGet, typename OwnerSet>
    void add(
        VarPage page,
        std::string_view title,
        T (OwnerGet::*get)(),
        void (OwnerSet::*set)(T),
        geode::CommonFilter filter = geode::CommonFilter::Float
    ) {
        m_vars[static_cast<int>(page)].emplace_back(
            title, filter,
            [get](GameObject* object) {
                return fmt::format("{}", (static_cast<OwnerGet*>(object)->*get)());
            },
            [set](GameObject* object, std::string text) {
                auto value = geode::utils::numFromString<T>(text);
                if (!value) {
                    return false;
                }
                (static_cast<OwnerSet*>(object)->*set)(value.unwrap());
                return true;
            }
        );
    }

    template <typename T, typename Owner>
    void add(
        VarPage page,
        std::string_view title,
        T Owner::*field,
        geode::CommonFilter filter = geode::CommonFilter::Float
    ) {
        m_vars[static_cast<int>(page)].emplace_back(
            title, filter,
            [field](GameObject* object) {
                return fmt::format("{}", static_cast<Owner*>(object)->*field);
            },
            [field](GameObject* object, std::string text) {
                auto value = geode::utils::numFromString<T>(text);
                if (!value) {
                    return false;
                }
                static_cast<Owner*>(object)->*field = value.unwrap();
                return true;
            }
        );
    }

    void add(
        VarPage page,
        std::string_view title,
        geode::CommonFilter filter,
        geode::Function<std::string(GameObject*)> read,
        geode::Function<bool(GameObject*, std::string)> write
    ) {
        m_vars[static_cast<int>(page)].emplace_back(title, filter, std::move(read), std::move(write));
    }

    std::vector<VarEntry*> varsForPage(int page) {
        auto vars = std::vector<VarEntry*>();
        for (auto& var : m_vars[page]) {
            vars.push_back(&var);
        }
        return vars;
    }

    static constexpr int pageCount() {
        return kPageCount;
    }
};

class EditObjectPopup : public geode::Popup {
public:
    static EditObjectPopup* create();

protected:
    bool init() override;

    void createInputs();
    void applyInputs();
    void setPage(int page);

    int m_page = 0;
    int m_lastPage = 0;
    geode::Ref<CCNode> m_grid = nullptr;
    geode::Ref<geode::Button> m_applyButton = nullptr;
    geode::Ref<geode::Button> m_left = nullptr;
    geode::Ref<geode::Button> m_right = nullptr;
    geode::WeakRef<GameObject> m_selectedObject = nullptr;
    std::vector<geode::Ref<geode::TextInput>> m_inputs;
    PageRegistry m_pages;
};
