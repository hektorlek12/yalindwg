#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <emscripten.h>
#include "dwg.h"
#include "dwg_api.h"
#include "codepages.h"

static Dwg_Data dwg;
static Dwg_Object_BLOCK_HEADER *ms = NULL;
static int cur_color = 256;
#define SETC(e) do { if ((e) && (e)->parent) { (e)->parent->color.index = (BITCODE_BSd)cur_color; } } while (0)

static char *dupstr (const char *s) { size_t n = strlen (s); char *r = (char *)malloc (n + 1); memcpy (r, s, n + 1); return r; }

EMSCRIPTEN_KEEPALIVE int yd_begin (void)
{
  memset (&dwg, 0, sizeof (dwg));
  dwg.header.version = R_2000;
  dwg.header.from_version = R_2000;
  dwg.header.codepage = CP_ANSI_1254;
  int err = dwg_add_Document (&dwg, 0);
  Dwg_Object *o = dwg_model_space_object (&dwg);
  ms = (o && o->tio.object) ? o->tio.object->tio.BLOCK_HEADER : NULL;
  return err + (ms ? 0 : 1000);
}
/* katman ekle; işleyici (handle) değerini döndürür */
EMSCRIPTEN_KEEPALIVE double yd_layer (const char *name, int color, int off)
{
  Dwg_Object_LAYER *l = dwg_add_LAYER (&dwg, "TMP");
  if (!l) return 0;
  l->name = dupstr (name);
  l->color.index = (BITCODE_BSd)color;
  if (off) l->on = 0;
  Dwg_Object *o = &dwg.object[l->parent->objid];
  return (double)o->handle.value;
}
EMSCRIPTEN_KEEPALIVE double yd_layer0 (void)
{
  Dwg_Object_Ref *r = dwg_find_tablehandle (&dwg, "0", "LAYER");
  return r ? (double)r->absolute_ref : 0;
}
EMSCRIPTEN_KEEPALIVE void yd_use (double handle, int color)
{
  dwg.header_vars.CLAYER = dwg_add_handleref (&dwg, 5, (BITCODE_RLL)handle, NULL);
  dwg.header_vars.CECOLOR.index = (BITCODE_BSd)color;
  cur_color = color;
}
EMSCRIPTEN_KEEPALIVE void yd_line (double x1, double y1, double x2, double y2)
{ dwg_point_3d a = {x1, y1, 0}, b = {x2, y2, 0}; Dwg_Entity_LINE *e = dwg_add_LINE (ms, &a, &b); SETC (e); }
EMSCRIPTEN_KEEPALIVE void yd_circle (double x, double y, double r)
{ dwg_point_3d c = {x, y, 0}; Dwg_Entity_CIRCLE *e = dwg_add_CIRCLE (ms, &c, r); SETC (e); }
EMSCRIPTEN_KEEPALIVE void yd_point (double x, double y)
{ dwg_point_3d p = {x, y, 0}; Dwg_Entity_POINT *e = dwg_add_POINT (ms, &p); SETC (e); }
EMSCRIPTEN_KEEPALIVE void yd_text (const char *s, double x, double y, double h, double rot, int ha, int va)
{
  dwg_point_3d p = {x, y, 0};
  Dwg_Entity_TEXT *t = dwg_add_TEXT (ms, "x", &p, h);
  if (!t) return;
  SETC (t);
  t->text_value = dupstr (s);
  t->rotation = rot;
  if (ha || va)
    {
      t->horiz_alignment = (BITCODE_BS)ha; t->vert_alignment = (BITCODE_BS)va;
      t->alignment_pt.x = x; t->alignment_pt.y = y;
    }
}
EMSCRIPTEN_KEEPALIVE void yd_poly (int n, const double *xy, int closed)
{
  if (n < 2) return;
  dwg_point_2d *pts = (dwg_point_2d *)malloc (sizeof (dwg_point_2d) * n);
  for (int i = 0; i < n; i++) { pts[i].x = xy[2*i]; pts[i].y = xy[2*i+1]; }
  Dwg_Entity_LWPOLYLINE *e = dwg_add_LWPOLYLINE (ms, n, pts);
  if (e && closed) e->flag |= 512;
  SETC (e);
  free (pts);
}
EMSCRIPTEN_KEEPALIVE int yd_write (void)
{
  unlink ("/out.dwg");
  return dwg_write_file ("/out.dwg", &dwg);
}
