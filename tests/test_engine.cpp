#include <gtest/gtest.h>
#include "engine.hpp"

TEST(EngineTest, Initialization) {
    auto& engine = agenx::Engine::getInstance();
    EXPECT_TRUE(engine.initialize("config/cluster.yaml"));
    engine.shutdown();
}

TEST(EngineTest, SubmitTask) {
    auto& engine = agenx::Engine::getInstance();
    engine.initialize("config/cluster.yaml");
    agenx::Task task;
    task.name = "test-task";
    EXPECT_TRUE(engine.submitTask(task));
    engine.shutdown();
}