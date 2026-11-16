// Feeds the input to the dedicated server's (engine/info.cpp) userinfo handling the way SV_ConnectClient
// (engine/sv_main.cpp) does with the userinfo argument of a client's "connect" packet: Info_IsValid on the raw
// string, the length check, a copy into client_t::userinfo[MAX_INFO_STRING], then the key lookups/edits and the
// transmitted-fields filter the server runs on it (SV_ExtractFromUserinfo, SV_FullClientUpdate).
#include "precompiled.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Environment the info code expects from the rest of the engine: console output (discarded) and the
// sv_rehlds_userinfo_transmitted_fields cvar (sv_main.cpp), set to a fixed list of keys.
void Con_Printf(const char *fmt, ...) {}
cvar_t sv_rehlds_userinfo_transmitted_fields = { "sv_rehlds_userinfo_transmitted_fields", "", 0, 0.0f, nullptr };

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	char *s = (char *)malloc(size + 1);
	memcpy(s, data, size);
	s[size] = '\0';

	// SV_ConnectClient: the engine rejects an over-long or invalid userinfo before storing it.
	if (Q_strlen(s) > MAX_INFO_STRING - 1 || !Info_IsValid(s))
	{
		free(s);
		return 0;
	}

	char userinfo[MAX_INFO_STRING];
	Q_strncpy(userinfo, s, sizeof(userinfo) - 1);
	userinfo[sizeof(userinfo) - 1] = 0;
	free(s);

	Info_ValueForKey(userinfo, "name");
	Info_ValueForKey(userinfo, "*hltv");
	Info_ValueForKey(userinfo, "rate");

	// Use the first key of the input for the per-key operations, as a client renaming a key would.
	char key[MAX_KV_LEN] = "name";
	if (userinfo[0] == '\\')
	{
		size_t n = 0;
		while (userinfo[1 + n] && userinfo[1 + n] != '\\' && n < sizeof(key) - 1)
		{
			key[n] = userinfo[1 + n];
			n++;
		}
		key[n] = '\0';
	}
	Info_IsKeyImportant(key);
	Info_ValueForKey(userinfo, key);
	Info_FindLargestKey(userinfo, MAX_INFO_STRING);

	char collected[MAX_INFO_STRING];
	collected[0] = 0;
	Info_CollectFields(collected, userinfo, sizeof(collected));
	Info_Print(userinfo);

	Info_SetValueForKey(userinfo, key, "value", MAX_INFO_STRING);
	Info_SetValueForStarKey(userinfo, "*sid", "76561197960265728", MAX_INFO_STRING);
	Info_SetValueForKey(userinfo, "model", Info_ValueForKey(userinfo, "name"), MAX_INFO_STRING);
	Info_RemoveKey(userinfo, key);
	Info_RemovePrefixedKeys(userinfo, '_');
	Info_IsValid(userinfo);
	return 0;
}

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
	// Read-only for the whole run: the filter list SV_FullClientUpdate applies, parsed once as the engine
	// does when the cvar changes.
	sv_rehlds_userinfo_transmitted_fields.string = (char *)"name model topcolor bottomcolor rate _vgui_menus *sid";
	Info_SetFieldsToTransmit();
	return 0;
}
