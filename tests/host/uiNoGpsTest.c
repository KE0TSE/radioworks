// SPDX-License-Identifier: MIT
// DM-36 has both signal tools but no GPS receiver.
#include <assert.h>
#include <stdio.h>
#include "sim/ui_sim.h"
#include "ui/ui_nav.h"

int main(void)
{
	sim_reset(&sim_geoms[0], SIM_MAP_K);
	assert(ui_scr[SCR_RSSI_GRAPH] == &ui_rssi_graph_screen);
	assert(ui_scr[SCR_SCOPE] == &ui_scope_screen);
	assert(ui_scr[SCR_GPS] == NULL);
	for (unsigned i = 0; i < 2; i++) {
		uint8_t scr = i ? SCR_SCOPE : SCR_RSSI_GRAPH;
		ui_push(scr, 0);
		assert(ui_depth() == 1 && ui_frame()->scr == scr);
		ui_push(SCR_GPS, 0);
		ui_push(SCR_COUNT, 0);
		assert(ui_depth() == 1 && ui_frame()->scr == scr);
		ui_pop();
		assert(ui_depth() == 0 && ui_frame()->scr == SCR_HOME);
	}
	puts("PASS uiNoGpsTest");
	return 0;
}
