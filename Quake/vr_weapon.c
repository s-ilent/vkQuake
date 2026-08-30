/*
===========================================================================
vr_weapon.c - Per-weapon offsets calibration database and 3D laser sight
===========================================================================
*/

#include "vr.h"

typedef struct {
	const char *model_name;
	float ofs_x, ofs_y, ofs_z;
	float scale;
} vr_weapon_offset_t;

static const vr_weapon_offset_t weapon_offsets[] = {
	{ "progs/v_axe.mdl",    -4.0f, 24.0f, 37.0f, 0.33f },
	{ "progs/v_shot.mdl",    1.5f,  1.0f, 10.0f, 0.50f },
	{ "progs/v_shot2.mdl",  -3.5f,  1.0f,  8.5f, 0.80f },
	{ "progs/v_nail.mdl",   -5.0f,  3.0f, 15.0f, 0.50f },
	{ "progs/v_nail2.mdl",   0.0f,  3.0f, 19.0f, 0.50f },
	{ "progs/v_rock.mdl",   10.0f,  1.5f, 13.0f, 0.50f },
	{ "progs/v_rock2.mdl",  10.0f,  7.0f, 19.0f, 0.50f },
	{ "progs/v_light.mdl",   3.0f,  4.0f, 13.0f, 0.50f },
	{ NULL, 0, 0, 0, 0 }
};

void VR_GetWeaponOffset(const char *name, float *ofs_x, float *ofs_y, float *ofs_z, float *scale)
{
	*ofs_x = 0; *ofs_y = 0; *ofs_z = 0; *scale = 1.0f;
	if (!name) return;

	for (int i = 0; weapon_offsets[i].model_name != NULL; i++)
	{
		if (!strcmp(name, weapon_offsets[i].model_name))
		{
			*ofs_x = weapon_offsets[i].ofs_x;
			*ofs_y = weapon_offsets[i].ofs_y;
			*ofs_z = weapon_offsets[i].ofs_z;
			*scale = weapon_offsets[i].scale;
			return;
		}
	}
}
