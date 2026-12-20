/*
 * Copyright (c) 2006-2026, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * Test Case Name: POSIX nanosleep / hrtimer mdelay duration
 *
 * Test Objectives:
 * - A delay that fits in 32 bits still waits about the requested time.
 * - A delay longer than 4.29s is not truncated to the low 32 bits of the
 *   nanosecond product (5s used to return after about 0.7s).
 *
 * Test Operations:
 * - nanosleep 200ms and 5s, and rt_clock_hrtimer_mdelay 100ms and 5s.
 * - Compare the elapsed tick count with the request.
 *
 * Expected Results:
 * - Each elapsed time stays inside the window below. The 5s cases fail
 *   on the old 32-bit wrap (about 700ms).
 *
 * Pass/Fail Criteria:
 * - The measured window matches the requested delay.
 */

#include <rtthread.h>
#include <sys/time.h>
#include <drivers/clock_time.h>
#include "utest.h"

#define NS_PER_MS 1000000L

static rt_uint32_t _elapsed_ms(rt_tick_t begin)
{
    rt_tick_t delta = rt_tick_get_delta(begin);

    return (rt_uint32_t)((rt_uint64_t)delta * 1000U / RT_TICK_PER_SECOND);
}

static void _expect_ms(const char *name, rt_uint32_t elapsed, rt_uint32_t low, rt_uint32_t high)
{
    LOG_I("%s elapsed=%u ms, expect %u..%u", name, elapsed, low, high);
    uassert_in_range(elapsed, low, high);
}

static void nanosleep_short_test(void)
{
    struct timespec req;
    rt_tick_t begin;

    req.tv_sec = 0;
    req.tv_nsec = 200 * NS_PER_MS;
    begin = rt_tick_get();
    uassert_int_equal(nanosleep(&req, RT_NULL), 0);
    _expect_ms("nanosleep 200ms", _elapsed_ms(begin), 150, 500);
}

static void nanosleep_five_seconds_test(void)
{
    struct timespec req;
    rt_tick_t begin;

    req.tv_sec = 5;
    req.tv_nsec = 0;
    begin = rt_tick_get();
    uassert_int_equal(nanosleep(&req, RT_NULL), 0);
    /* Old code slept ~700ms here. */
    _expect_ms("nanosleep 5s", _elapsed_ms(begin), 4500, 6500);
}

static void mdelay_short_test(void)
{
    struct rt_clock_hrtimer timer;
    rt_tick_t begin;

    rt_clock_hrtimer_delay_init(&timer);
    begin = rt_tick_get();
    uassert_int_equal(rt_clock_hrtimer_mdelay(&timer, 100), RT_EOK);
    rt_clock_hrtimer_delay_detach(&timer);
    _expect_ms("mdelay 100ms", _elapsed_ms(begin), 80, 300);
}

static void mdelay_five_seconds_test(void)
{
    struct rt_clock_hrtimer timer;
    rt_tick_t begin;

    rt_clock_hrtimer_delay_init(&timer);
    begin = rt_tick_get();
    uassert_int_equal(rt_clock_hrtimer_mdelay(&timer, 5000), RT_EOK);
    rt_clock_hrtimer_delay_detach(&timer);
    /* Old code slept ~700ms here (5000 * 1000000 wrapped). */
    _expect_ms("mdelay 5000ms", _elapsed_ms(begin), 4500, 6500);
}

static rt_err_t utest_tc_init(void)
{
    return RT_EOK;
}

static rt_err_t utest_tc_cleanup(void)
{
    return RT_EOK;
}

static void testcase(void)
{
    UTEST_UNIT_RUN(nanosleep_short_test);
    UTEST_UNIT_RUN(mdelay_short_test);
    UTEST_UNIT_RUN(nanosleep_five_seconds_test);
    UTEST_UNIT_RUN(mdelay_five_seconds_test);
}

UTEST_TC_EXPORT(testcase, "components.libc.nanosleep", utest_tc_init, utest_tc_cleanup, 30);
