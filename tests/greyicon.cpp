/*
 * What broke FOX's toolbars on motif-on-qt, checked through FOX itself:
 * an icon's shape and etch masks (1-bit ZPixmap images written with a GC
 * whose colours are all ones), and a greyed ("sunken") icon, which FOX
 * draws with XCopyPlane in GXandInverted and then GXor. Also plain
 * drawing and reading back an image, and text measured with a core font.
 * Runs headless (QT_QPA_PLATFORM=offscreen).
 */
#include <fx.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf (stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); exit (1); } } while (0)

static const FXColor MAGENTA = FXRGB (255, 0, 255);

static FXColor rgb (FXColor c) { return c & FXRGBA (255, 255, 255, 0); }

int main (int argc, char **argv)
{
  FXApp app ("greyicon", "fox-made-qt");
  app.init (argc, argv);
  FXMainWindow *win = new FXMainWindow (&app, "greyicon", NULL, NULL, DECOR_ALL, 0, 0, 100, 100);
  app.create ();
  (void) win;

  /* a 4x4 icon: left half black, right half transparent */
  static FXColor pix[16];
  for (int i = 0; i < 16; i++) pix[i] = (i % 4) < 2 ? FXRGB (0, 0, 0) : MAGENTA;
  FXIcon *icon = new FXIcon (&app, pix, MAGENTA, IMAGE_ALPHACOLOR, 4, 4);
  icon->create ();

  FXColor base = app.getBaseColor (), hilite = app.getHiliteColor ();
  FXColor shadow = FXRGB ((85 * FXREDVAL (base)) / 100, (85 * FXGREENVAL (base)) / 100, (85 * FXBLUEVAL (base)) / 100);

  FXImage *img = new FXImage (&app, NULL, IMAGE_KEEP | IMAGE_OWNED, 8, 8);
  img->create ();
  {
    FXDCWindow dc (img);
    dc.setForeground (base);
    dc.fillRectangle (0, 0, 8, 8);
    dc.drawIconSunken (icon, 0, 0);
  }
  img->restore ();

  /* the black part: shadow colour; the transparent part: untouched; the
   * highlight shows one pixel right and down of the shape */
  CHECK (rgb (img->getPixel (0, 0)) == rgb (shadow));
  CHECK (rgb (img->getPixel (1, 3)) == rgb (shadow));
  CHECK (rgb (img->getPixel (3, 0)) == rgb (base));
  CHECK (rgb (img->getPixel (2, 1)) == rgb (hilite));
  CHECK (rgb (img->getPixel (6, 6)) == rgb (base));

  /* a normal icon keeps its transparent part */
  {
    FXDCWindow dc (img);
    dc.setForeground (FXRGB (0, 0, 255));
    dc.fillRectangle (0, 0, 8, 8);
    dc.drawIcon (icon, 2, 2);
  }
  img->restore ();
  CHECK (rgb (img->getPixel (2, 2)) == rgb (FXRGB (0, 0, 0)));
  CHECK (rgb (img->getPixel (5, 2)) == rgb (FXRGB (0, 0, 255)));

  /* text: the default font measures, wider text measures wider */
  FXFont *font = app.getNormalFont ();
  CHECK (font->getFontHeight () > 6);
  CHECK (font->getTextWidth ("MMMM", 4) > font->getTextWidth ("iiii", 4));

  printf ("greyicon: ok\n");
  return 0;
}
