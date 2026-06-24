#include <gtest/gtest.h>
#include "scheduler.hpp"

TEST(SchedulerTest, TaskQueue) {
    agenx::Scheduler scheduler;
    agenx::ClusterManager cluster;
    agenx::SharedMemory shm;
    scheduler.initialize(&cluster, &shm);
    agenx::Task task;
    task.id = "task-1";
    EXPECT_TRUE(scheduler.submitTask(task));
    auto tasks = scheduler.getTasks(agenx::TaskStatus::PENDING);
    EXPECT_EQ(tasks.size(), 1);
    scheduler.shutdown();
}