#include "test_panels.hpp"
#include "ui/panels/panel.hpp"

#include <gtest/gtest.h>

#include <memory>
#include <thread>
#include <type_traits>

namespace UI::Panels
{
    namespace
    {
        class CountingPanel : public IPanel
        {
        public:
            void Draw() override
            {
                ++Draws;
            }

            int Draws = 0;
        };
    } // namespace

    static_assert(std::is_abstract_v<IPanel>);
    static_assert(std::has_virtual_destructor_v<IPanel>);
    static_assert(!std::is_copy_constructible_v<IPanel>);
    static_assert(!std::is_move_constructible_v<IPanel>);
    static_assert(!std::is_abstract_v<CountingPanel>);

    TEST(PanelTest, CustomPanelImplementsDraw)
    {
        CountingPanel panel;
        IPanel& base = panel;

        base.Draw();
        base.Draw();
        EXPECT_EQ(panel.Draws, 2);
    }

    TEST(PanelTest, IdsAreUniqueAndImGuiHidden)
    {
        const CountingPanel first;
        const TestSupport::FunctionPanel second;
        const CountingPanel third;

        const std::set<std::string> ids { std::string(first.GetId()),
                                          std::string(second.GetId()),
                                          std::string(third.GetId()) };
        EXPECT_EQ(ids.size(), 3U);
        for (const auto& id : ids)
            EXPECT_TRUE(id.starts_with("##")) << id;
    }

    TEST(PanelTest, IdIsStable)
    {
        const CountingPanel panel;
        EXPECT_EQ(panel.GetId(), panel.GetId());
    }

    TEST(PanelTest, EnabledByDefaultAndToggles)
    {
        CountingPanel panel;
        EXPECT_TRUE(panel.IsEnabled());

        panel.SetEnabled(false);
        EXPECT_FALSE(panel.IsEnabled());
        panel.SetEnabled(true);
        EXPECT_TRUE(panel.IsEnabled());
    }

    TEST(PanelTest, EnabledCanBeSetFromAnotherThread)
    {
        CountingPanel panel;
        std::thread([&panel] { panel.SetEnabled(false); }).join();
        EXPECT_FALSE(panel.IsEnabled());
    }

    TEST(PanelTest, DestroyedThroughBasePointer)
    {
        static int destroyed = 0;
        struct Tracked : IPanel
        {
            Tracked() = default;
            ~Tracked() override
            {
                ++destroyed;
            }
            void Draw() override
            {}
        };

        destroyed = 0;
        std::unique_ptr<IPanel> panel = std::make_unique<Tracked>();
        panel.reset();
        EXPECT_EQ(destroyed, 1);
    }
} // namespace UI::Panels
