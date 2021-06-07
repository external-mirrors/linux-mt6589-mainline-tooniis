// SPDX-License-Identifier: GPL-2.0-only
/*
 * Author: Yassine Oudjana <y.oudjana@protonmail.com>
 */

#include <linux/clk.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/slab.h>
#include <linux/mfd/syscon.h>

#include "clk-mtk.h"
#include "clk-gate.h"

#include <dt-bindings/clock/mt7622-clk.h>

#define CON0_MT6589_RST_BAR	BIT(27)

static const struct mtk_pll_data plls[] = {
	{
		.id = CLK_APMIXED_ARMPLL,
		.name = "armpll",
		.reg = 0x200,
		.pwr_reg = 0x218,
		.en_mask = 0x80000001,
		.fmax = 1300000000,
		.pd_reg = 0x204,
		.pd_shift = 24,
		.pcwbits = 21,
		.pcw_reg = 0x204,
		.pcw_shift = 0,
	},
	{
		.id = CLK_APMIXED_MAINPLL,
		.name = "mainpll",
		.reg = 0x21c,
		.pwr_reg = 0x234,
		.en_mask = 0xf0000001,
		.flags = HAVE_RST_BAR,
		.rst_bar_mask = CON0_MT6589_RST_BAR,
		.fmax = 1612000000,
		.pd_reg = 0x21c,
		.pd_shift = 6,
		.pcwbits = 21,
		.pcw_reg = 0x220,
		.pcw_shift = 0,
	},
	{
		.id = CLK_APMIXED_UNIVPLL,
		.name = "univpll",
		.reg = 0x238,
		.en_mask = 0xf3000001,
		.flags = HAVE_RST_BAR,
		.rst_bar_mask = CON0_MT6589_RST_BAR,
		.fmax = 1248000000,
		.pd_reg = 0x238,
		.pd_shift = 6,
		.pcwbits = 7,
		.pcw_reg = 0x238,
		.pcw_shift = 8,
	},
	{
		.id = CLK_APMIXED_MMPLL,
		.name = "mmpll",
		.reg = 0x240,
		.en_mask = 0xf0000001,
		.flags = HAVE_RST_BAR,
		.rst_bar_mask = CON0_MT6589_RST_BAR,
		.fmax = 1430000000,
		.pd_reg = 0x240,
		.pd_shift = 6,
		.pcwbits = 7,
		.pcw_reg = 0x240,
		.pcw_shift = 8,
	},
	{
		.id = CLK_APMIXED_ISPPLL,
		.name = "isppll",
		.reg = 0x248,
		.en_mask = 0x80000001,
		.fmax = 1664000000,
		.pd_reg = 0x248,
		.pd_shift = 6,
		.pcwbits = 7,
		.pcw_reg = 0x248,
		.pcw_shift = 8,
	},
	{
		.id = CLK_APMIXED_MSDCPLL,
		.name = "msdcpll",
		.reg = 0x250,
		.pwr_reg = 0x268,
		.en_mask = 0x80000001,
		.fmax = 1664000000,
		.pd_reg = 0x250,
		.pd_shift = 6,
		.pcwbits = 21,
		.pcw_reg = 0x254,
		.pcw_shift = 0,
	},
	{
		.id = CLK_APMIXED_TVDPLL,
		.name = "tvdpll",
		.reg = 0x26c,
		.pwr_reg = 0x284,
		.en_mask = 0x80000001,
		.fmax = 2376000000,
		.pd_reg = 0x26c,
		.pd_shift = 6,
		.pcwbits = 21,
		.pcw_reg = 0x270,
		.pcw_shift = 0,
	},
	{
		.id = CLK_APMIXED_LVDSPLL,
		.name = "lvdspll",
		.reg = 0x288,
		.pwr_reg = 0x2a0,
		.en_mask = 0x80000001,
		.fmax = 1300000000,
		.pd_reg = 0x288,
		.pd_shift = 6,
		.pcwbits = 21,
		.pcw_reg = 0x28c,
		.pcw_shift = 0,
	},
};

static const struct mtk_fixed_factor top_divs[] __initconst = {
	FACTOR(CLK_TOP_MAINPLL_806M, "mainpll_806m", "mainpll", 1, 2),
	FACTOR(CLK_TOP_MAINPLL_537P3M, "mainpll_537p3m", "mainpll", 1, 3),
	FACTOR(CLK_TOP_MAINPLL_322P4M, "mainpll_322p4m", "mainpll", 1, 5),
	FACTOR(CLK_TOP_MAINPLL_230P3M, "mainpll_230p3m", "mainpll", 1, 7),

	FACTOR(CLK_TOP_UNIVPLL_624M, "univpll_624m", "univpll", 1, 2),
	FACTOR(CLK_TOP_UNIVPLL_416M, "univpll_416m", "univpll", 1, 3),
	FACTOR(CLK_TOP_UNIVPLL_249P6M, "univpll_249p6m", "univpll", 1, 5),
	FACTOR(CLK_TOP_UNIVPLL_178P3M, "univpll_178p3m", "univpll", 1, 7),
	FACTOR(CLK_TOP_UNIVPLL_48M, "univpll_48m", "univpll", 1, 26),

	FACTOR(CLK_TOP_MMPLL_D2, "mmpll_d2", "mmpll", 1, 2),
	FACTOR(CLK_TOP_MMPLL_D3, "mmpll_d3", "mmpll", 1, 3),
	FACTOR(CLK_TOP_MMPLL_D5, "mmpll_d5", "mmpll", 1, 5),
	FACTOR(CLK_TOP_MMPLL_D7, "mmpll_d7", "mmpll", 1, 7),

	FACTOR(CLK_TOP_LVDSPLL_D2, "lvdspll_180m", "lvdspll", 1, 2),

	FACTOR(CLK_TOP_LVDSTX_CLKDIG_CT, "lvdstx_clkdig_cts", "lvdspll", 1, 1),

	FACTOR(CLK_TOP_TVHDMI_H, "tvhdmi_h_ck", "tvdpll", 1, 1),

	FACTOR(CLK_TOP_HDMITX_CLKDIG_D2, "hdmitx_clkdig_d2", "hdmitx_clkdig_cts", 1, 2),
	FACTOR(CLK_TOP_HDMITX_CLKDIG_D3, "hdmitx_clkdig_d3", "hdmitx_clkdig_cts", 1, 3),

	FACTOR(CLK_TOP_TVHDMI_D2, "tvhdmi_d2", "tvhdmi_h_ck", 1, 2),
	FACTOR(CLK_TOP_TVHDMI_D4, "tvhdmi_d4", "tvhdmi_h_ck", 1, 4),

	FACTOR(CLK_TOP_MEMPLL_MCK_D4, "mempll_mck_d4", "clkph_mck", 1, 4),
};
