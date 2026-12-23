// SPDX-License-Identifier: GPL-2.0-only
/*
 * Samsung AMS601NT22 panel found in the Meizu 16th (M1882).
 *
 * Command sequences and power requirements are derived from the M1882
 * vendor device tree. The panel is driven by a Samsung SOFEF00 DDIC.
 */

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regulator/consumer.h>

#include <video/mipi_display.h>

#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>
#include <drm/drm_probe_helper.h>

struct ams601nt22 {
	struct drm_panel panel;
	struct mipi_dsi_device *dsi;
	struct regulator_bulk_data *supplies;
	struct gpio_desc *reset_gpio;
};

static const struct regulator_bulk_data ams601nt22_supplies[] = {
	{ .supply = "vddio" },
	{ .supply = "vdd" },
};

static inline struct ams601nt22 *to_ams601nt22(struct drm_panel *panel)
{
	return container_of(panel, struct ams601nt22, panel);
}

static void ams601nt22_reset(struct ams601nt22 *ctx)
{
	gpiod_set_value_cansleep(ctx->reset_gpio, 0);
	usleep_range(10000, 11000);
	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	usleep_range(10000, 11000);
	gpiod_set_value_cansleep(ctx->reset_gpio, 0);
	usleep_range(10000, 11000);
}

static int ams601nt22_power_on(struct ams601nt22 *ctx)
{
	int ret;

	/* The vendor power table enables 1.8 V VDDIO before 3.0 V VDD. */
	ret = regulator_enable(ctx->supplies[0].consumer);
	if (ret)
		return ret;

	usleep_range(1000, 1100);

	ret = regulator_enable(ctx->supplies[1].consumer);
	if (ret)
		regulator_disable(ctx->supplies[0].consumer);

	return ret;
}

static void ams601nt22_power_off(struct ams601nt22 *ctx)
{
	regulator_disable(ctx->supplies[1].consumer);
	usleep_range(1000, 1100);
	regulator_disable(ctx->supplies[0].consumer);
}

static int ams601nt22_on(struct ams601nt22 *ctx)
{
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };

	mipi_dsi_dcs_exit_sleep_mode_multi(&dsi_ctx);
	mipi_dsi_msleep(&dsi_ctx, 21);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0x5a, 0x5a);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xfc, 0x5a, 0x5a);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb0, 0x03);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd2, 0x9e);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0xa5, 0xa5);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xfc, 0xa5, 0xa5);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0x5a, 0x5a);
	mipi_dsi_dcs_set_tear_on_multi(&dsi_ctx, MIPI_DSI_DCS_TEAR_MODE_VBLANK);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0xa5, 0xa5);
	mipi_dsi_dcs_set_page_address_multi(&dsi_ctx, 0x0000, 0x086f);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0x5a, 0x5a);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb0, 0x01);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xbb, 0x03);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb0, 0x03);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xef, 0x33, 0x31, 0x14);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0xa5, 0xa5);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, MIPI_DCS_WRITE_CONTROL_DISPLAY,
					     0x28);
	mipi_dsi_dcs_set_display_brightness_multi(&dsi_ctx, 0x0000);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, MIPI_DCS_WRITE_POWER_SAVE, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0x5a, 0x5a);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0x5a, 0x5a);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb0, 0x05);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb1, 0x03);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0xa5, 0xa5);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb0, 0x02);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe2,
				     0xb0, 0x0c, 0x04, 0x3c, 0xd3, 0x12, 0x07,
				     0x04, 0xae, 0x47, 0xe8, 0xcb, 0xc4, 0x11,
				     0xc1, 0xe9, 0xe9, 0x17, 0xff, 0xff, 0xff,
				     0xef, 0x11, 0x05, 0x00, 0xc4, 0x00, 0x07,
				     0x04, 0xb5, 0x00, 0xda, 0xc1, 0xff, 0x16,
				     0xc6, 0xe8, 0xe8, 0x0e, 0xff, 0xff, 0xff,
				     0xbb, 0x03, 0x00, 0x12, 0xdc, 0x01, 0x06,
				     0x04, 0xa6, 0x0d, 0xf2, 0xc8, 0xc4, 0x0a,
				     0xde, 0xd4, 0xed, 0x05, 0xff, 0xff, 0xff);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0xa5, 0xa5);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0x5a, 0x5a);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb0, 0x01);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe2, 0x01);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0xa5, 0xa5);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf0, 0x5a, 0x5a);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb0, 0x02);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd5, 0x02, 0x00, 0x14, 0x14);
	mipi_dsi_msleep(&dsi_ctx, 110);

	return dsi_ctx.accum_err;
}

static int ams601nt22_enable(struct drm_panel *panel)
{
	struct ams601nt22 *ctx = to_ams601nt22(panel);
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };

	mipi_dsi_dcs_set_display_on_multi(&dsi_ctx);

	return dsi_ctx.accum_err;
}

static int ams601nt22_disable(struct drm_panel *panel)
{
	struct ams601nt22 *ctx = to_ams601nt22(panel);
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };

	mipi_dsi_dcs_set_display_off_multi(&dsi_ctx);
	mipi_dsi_dcs_enter_sleep_mode_multi(&dsi_ctx);
	mipi_dsi_msleep(&dsi_ctx, 120);

	return dsi_ctx.accum_err;
}

static int ams601nt22_prepare(struct drm_panel *panel)
{
	struct ams601nt22 *ctx = to_ams601nt22(panel);
	struct device *dev = &ctx->dsi->dev;
	int ret;

	ret = ams601nt22_power_on(ctx);
	if (ret)
		return dev_err_probe(dev, ret, "Failed to enable panel supplies\n");

	ams601nt22_reset(ctx);

	ret = ams601nt22_on(ctx);
	if (ret) {
		dev_err(dev, "Failed to initialize panel: %d\n", ret);
		gpiod_set_value_cansleep(ctx->reset_gpio, 1);
		ams601nt22_power_off(ctx);
	}

	return ret;
}

static int ams601nt22_unprepare(struct drm_panel *panel)
{
	struct ams601nt22 *ctx = to_ams601nt22(panel);

	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	ams601nt22_power_off(ctx);

	return 0;
}

static const struct drm_display_mode ams601nt22_mode = {
	.clock = (1080 + 128 + 24 + 60) * (2160 + 8 + 4 + 12) * 60 / 1000,
	.hdisplay = 1080,
	.hsync_start = 1080 + 128,
	.hsync_end = 1080 + 128 + 24,
	.htotal = 1080 + 128 + 24 + 60,
	.vdisplay = 2160,
	.vsync_start = 2160 + 8,
	.vsync_end = 2160 + 8 + 4,
	.vtotal = 2160 + 8 + 4 + 12,
	.width_mm = 68,
	.height_mm = 136,
	.type = DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED,
};

static int ams601nt22_get_modes(struct drm_panel *panel,
				struct drm_connector *connector)
{
	return drm_connector_helper_get_modes_fixed(connector, &ams601nt22_mode);
}

static const struct drm_panel_funcs ams601nt22_panel_funcs = {
	.prepare = ams601nt22_prepare,
	.enable = ams601nt22_enable,
	.disable = ams601nt22_disable,
	.unprepare = ams601nt22_unprepare,
	.get_modes = ams601nt22_get_modes,
};

static int ams601nt22_bl_update_status(struct backlight_device *bl)
{
	struct mipi_dsi_device *dsi = bl_get_data(bl);
	struct ams601nt22 *ctx = mipi_dsi_get_drvdata(dsi);
	u16 brightness = backlight_get_brightness(bl);
	int ret;

	if (!ctx->panel.enabled)
		return 0;

	dsi->mode_flags &= ~MIPI_DSI_MODE_LPM;
	ret = mipi_dsi_dcs_set_display_brightness_large(dsi, brightness);
	dsi->mode_flags |= MIPI_DSI_MODE_LPM;

	return ret;
}

static const struct backlight_ops ams601nt22_bl_ops = {
	.update_status = ams601nt22_bl_update_status,
};

static struct backlight_device *
ams601nt22_create_backlight(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	const struct backlight_properties props = {
		.type = BACKLIGHT_RAW,
		.brightness = 512,
		.max_brightness = 1023,
	};

	return devm_backlight_device_register(dev, dev_name(dev), dev, dsi,
					      &ams601nt22_bl_ops, &props);
}

static int ams601nt22_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct ams601nt22 *ctx;
	int ret;

	ctx = devm_drm_panel_alloc(dev, struct ams601nt22, panel,
				   &ams601nt22_panel_funcs,
				   DRM_MODE_CONNECTOR_DSI);
	if (IS_ERR(ctx))
		return PTR_ERR(ctx);

	ret = devm_regulator_bulk_get_const(dev, ARRAY_SIZE(ams601nt22_supplies),
					    ams601nt22_supplies, &ctx->supplies);
	if (ret)
		return dev_err_probe(dev, ret, "Failed to get panel supplies\n");

	ctx->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(ctx->reset_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->reset_gpio),
				     "Failed to get reset GPIO\n");

	ctx->dsi = dsi;
	mipi_dsi_set_drvdata(dsi, ctx);

	dsi->lanes = 4;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags = MIPI_DSI_CLOCK_NON_CONTINUOUS | MIPI_DSI_MODE_LPM;

	ctx->panel.prepare_prev_first = true;

	ctx->panel.backlight = ams601nt22_create_backlight(dsi);
	if (IS_ERR(ctx->panel.backlight))
		return dev_err_probe(dev, PTR_ERR(ctx->panel.backlight),
				     "Failed to create backlight\n");

	drm_panel_add(&ctx->panel);

	ret = mipi_dsi_attach(dsi);
	if (ret < 0) {
		drm_panel_remove(&ctx->panel);
		return dev_err_probe(dev, ret, "Failed to attach to DSI host\n");
	}

	return 0;
}

static void ams601nt22_remove(struct mipi_dsi_device *dsi)
{
	struct ams601nt22 *ctx = mipi_dsi_get_drvdata(dsi);
	int ret;

	ret = mipi_dsi_detach(dsi);
	if (ret < 0)
		dev_err(&dsi->dev, "Failed to detach from DSI host: %d\n", ret);

	drm_panel_remove(&ctx->panel);
}

static const struct of_device_id ams601nt22_of_match[] = {
	{ .compatible = "samsung,sofef00-ams601nt22" },
	{ }
};
MODULE_DEVICE_TABLE(of, ams601nt22_of_match);

static struct mipi_dsi_driver ams601nt22_driver = {
	.probe = ams601nt22_probe,
	.remove = ams601nt22_remove,
	.driver = {
		.name = "panel-samsung-ams601nt22",
		.of_match_table = ams601nt22_of_match,
	},
};
module_mipi_dsi_driver(ams601nt22_driver);

MODULE_AUTHOR("MeizuCustoms and postmarketOS contributors");
MODULE_DESCRIPTION("DRM driver for Samsung AMS601NT22 AMOLED panel");
MODULE_LICENSE("GPL");
