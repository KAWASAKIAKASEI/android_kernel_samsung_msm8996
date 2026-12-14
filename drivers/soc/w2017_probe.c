/*
 * w2017_screen_probe.c
 *
 * Debug-only helper for the SM-W2017 bring-up: paint progress markers into the
 * bootloader's continuous splash framebuffer (cont_splash_mem at 0x9a400000 per
 * the device tree) so the display can be used as a log channel before the mdss
 * driver comes up.  On panic, the panic message is rendered with the built-in
 * VGA 8x16 font.
 *
 * Enabled only by CONFIG_W2017_SCREEN_PROBE (default n).
 */
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/notifier.h>
#include <linux/font.h>
#include <linux/io.h>
#include <linux/delay.h>
#include <linux/string.h>

#define SPLASH_PHYS		0x9a400000UL
#define SPLASH_BYTES		0x1c00000UL	/* 28 MiB reserved */

#define COL_WHITE		0xffffffff
#define COL_YELLOW		0xffffff00
#define COL_GREEN		0xff00ff00
#define COL_BLUE		0xff0000ff
#define COL_RED			0xffff0000

static u32 *splash;

static void fill_region(u32 color, unsigned long bytes)
{
	unsigned long i, n;

	if (!splash)
		return;
	if (bytes > SPLASH_BYTES)
		bytes = SPLASH_BYTES;
	n = bytes / sizeof(u32);
	for (i = 0; i < n; i++)
		writel_relaxed(color, &splash[i]);
	mb();
}

/* One 8x16 glyph is 16 bytes, one byte per row, MSB = leftmost pixel. */
static void draw_text_band(const char *s, int stride_px, int x0, int y0,
			   int max_cols)
{
	const unsigned char *font = font_vga_8x16.data;
	int x = x0, y = y0;
	int col = 0;

	while (*s && y < 2400) {
		unsigned char c = *s++;
		const unsigned char *g;
		int row, bit;

		if (c == '\n' || col >= max_cols) {
			x = x0;
			y += font_vga_8x16.height;
			col = 0;
			if (c == '\n')
				continue;
		}
		if (c < 32 || c > 126)
			c = '?';
		g = font + (unsigned int)c * font_vga_8x16.height;
		for (row = 0; row < font_vga_8x16.height; row++) {
			unsigned char v = g[row];
			u32 *p = splash + (unsigned long)(y + row) * stride_px + x;

			for (bit = 0; bit < font_vga_8x16.width; bit++)
				p[bit] = (v & (0x80 >> bit)) ? COL_WHITE : COL_RED;
		}
		x += font_vga_8x16.width;
		col++;
	}
}

static void render_panic(const char *msg)
{
	static const int strides[] = { 800, 720, 1080 };
	static const int ys[] = { 64, 900, 1700 };
	int i;

	if (!splash)
		return;

	for (i = 0; i < ARRAY_SIZE(strides); i++) {
		int stride = strides[i];
		unsigned long band = (unsigned long)stride * 1200 * sizeof(u32);
		unsigned long j;

		if (band > SPLASH_BYTES)
			band = SPLASH_BYTES;
		for (j = 0; j < band / sizeof(u32); j++)
			writel_relaxed(COL_RED, &splash[j]);
		draw_text_band(msg, stride, 8, ys[i], stride / 8 - 2);
	}
	mb();
}

static int screen_panic_notify(struct notifier_block *self,
			       unsigned long v, void *ptr)
{
	render_panic(ptr ? (const char *)ptr : "panic (no message)");
	return NOTIFY_DONE;
}

static struct notifier_block screen_panic_blk = {
	.notifier_call = screen_panic_notify,
};

/*
 * PROBE: if the kernel ever executes early_initcall, force an immediate
 * watchdog bite by reprogramming the APSS WDT (qcom,wdt@9830000) with a
 * 1-tick bite time.  Falls back to a deliberate NULL dereference (panic on
 * oops is enabled) so that reaching this point is observable either way.
 */
#define WDT_PHYS	0x9830000UL
#define WDT0_RST	0x04
#define WDT0_EN		0x08
#define WDT0_BARK_TIME	0x10
#define WDT0_BITE_TIME	0x14

static noinline void __init force_reset_probe(void)
{
	void __iomem *wdt = ioremap(WDT_PHYS, 0x1000);

	if (wdt) {
		writel_relaxed(1, wdt + WDT0_BARK_TIME);
		writel_relaxed(1, wdt + WDT0_BITE_TIME);
		writel_relaxed(1, wdt + WDT0_EN);
		writel_relaxed(0, wdt + WDT0_RST);
		mb();
		udelay(1000);
	}
	*(volatile int *)0 = 0;
	for (;;)
		cpu_relax();
}

static int __init screen_probe_init(void)
{
	splash = phys_to_virt(SPLASH_PHYS);
	atomic_notifier_chain_register(&panic_notifier_list, &screen_panic_blk);
	fill_region(COL_WHITE, 1UL << 20);
#if CONFIG_W2017_RESET_STAGE == 0
	force_reset_probe();
#endif
	return 0;
}
early_initcall(screen_probe_init);

static int __init screen_probe_subsys(void)
{
	fill_region(COL_YELLOW, 1UL << 20);
#if CONFIG_W2017_RESET_STAGE == 4
	force_reset_probe();
#endif
	return 0;
}
subsys_initcall(screen_probe_subsys);

static int __init screen_probe_device(void)
{
	fill_region(COL_GREEN, 1UL << 20);
#if CONFIG_W2017_RESET_STAGE == 6
	force_reset_probe();
#endif
	return 0;
}
device_initcall(screen_probe_device);

static int __init screen_probe_late(void)
{
	fill_region(COL_BLUE, 1UL << 20);
#if CONFIG_W2017_RESET_STAGE == 7
	force_reset_probe();
#endif
	return 0;
}
late_initcall(screen_probe_late);

static int __init screen_probe_fs(void)
{
#if CONFIG_W2017_RESET_STAGE == 5
	force_reset_probe();
#endif
	return 0;
}
fs_initcall(screen_probe_fs);
