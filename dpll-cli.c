/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright 2026 Vincent Jardin, Free Mobile <vjardin@free.fr> */
/*
 * dpll-cli: minimal userspace CLI for the kernel DPLL Generic Netlink
 * family.
 *
 *   dpll-cli dev get   DPLL_CMD_DEVICE_GET dump
 *   dpll-cli pin get   DPLL_CMD_PIN_GET dump
 */

#include <err.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <ynl.h>
#include "dpll-user.h"

static const char *opt_progname = "dpll-cli";

static void
usage(FILE *fp) {
	fprintf(fp,
"Usage: %s <object> <command>\n"
"\n"
"Objects + commands:\n"
"  dev  get       dump all DPLL devices registered with the kernel\n"
"                 (id, type, mode, lock-status, clock-id, temp)\n"
"  pin  get       dump all DPLL pins (id, type, frequency, labels,\n"
"                 per-parent-device direction/state/priority)\n"
"\n"
"This is a thin wrapper over the kernel DPLL Generic Netlink family\n"
"(linux/dpll.h, Documentation/netlink/specs/dpll.yaml). It coexists\n"
"with the in-tree zl3073x driver.\n",
	opt_progname);
}

static int
do_dev_get(void) {
	struct ynl_error yerr;
	struct ynl_sock *ys;
	struct dpll_device_get_list *devs;
	int n = 0;

	ys = ynl_sock_create(&ynl_dpll_family, &yerr);
	if (!ys)
		errx(EXIT_FAILURE, "ynl_sock_create(dpll): %s", yerr.msg);

	devs = dpll_device_get_dump(ys);
	if (!devs) {
		warnx("dpll_device_get_dump: %s", ys->err.msg);
		ynl_sock_destroy(ys);
		return EXIT_FAILURE;
	}

	ynl_dump_foreach(devs, d) {
		printf("dpll %u\n", d->id);
		if (d->_len.module_name)
			printf("  module       : %s\n", d->module_name);
		if (d->_present.type)
			printf("  type         : %s\n",
			       dpll_type_str(d->type));
		if (d->_present.mode)
			printf("  mode         : %s\n",
			       dpll_mode_str(d->mode));
		if (d->_present.lock_status)
			printf("  lock-status  : %s\n",
			       dpll_lock_status_str(d->lock_status));
		if (d->_present.lock_status_error)
			printf("  lock-error   : %s\n",
			       dpll_lock_status_error_str(d->lock_status_error));
		if (d->_present.clock_id)
			printf("  clock-id     : 0x%016llx\n",
			       (unsigned long long)d->clock_id);
		if (d->_present.temp)
			printf("  temp         : %d.%03d C\n",
			       d->temp / 1000, abs(d->temp % 1000));
		if (d->_present.phase_offset_monitor)
			printf("  phase-mon    : %s\n",
			       dpll_feature_state_str(d->phase_offset_monitor));
		if (d->_present.frequency_monitor)
			printf("  freq-mon     : %s\n",
			       dpll_feature_state_str(d->frequency_monitor));
		n++;
	}
	if (!n)
		printf("(no DPLL devices registered)\n");

	dpll_device_get_list_free(devs);
	ynl_sock_destroy(ys);

	return EXIT_SUCCESS;
}

static int
do_pin_get(void) {
	struct ynl_error yerr;
	struct ynl_sock *ys;
	struct dpll_pin_get_req_dump *req;
	struct dpll_pin_get_list *pins;
	int n = 0;

	ys = ynl_sock_create(&ynl_dpll_family, &yerr);
	if (!ys)
		errx(EXIT_FAILURE, "ynl_sock_create(dpll): %s", yerr.msg);

	req = dpll_pin_get_req_dump_alloc();
	pins = dpll_pin_get_dump(ys, req);
	dpll_pin_get_req_dump_free(req);
	if (!pins) {
		warnx("dpll_pin_get_dump: %s", ys->err.msg);
		ynl_sock_destroy(ys);
		return EXIT_FAILURE;
	}

	ynl_dump_foreach(pins, p) {
		printf("pin %u\n", p->id);
		if (p->_len.module_name)
			printf("  module       : %s\n", p->module_name);
		if (p->_len.board_label)
			printf("  board-label  : %s\n", p->board_label);
		if (p->_len.panel_label)
			printf("  panel-label  : %s\n", p->panel_label);
		if (p->_len.package_label)
			printf("  package-label: %s\n", p->package_label);
		if (p->_present.type)
			printf("  type         : %s\n",
			       dpll_pin_type_str(p->type));
		if (p->_present.frequency)
			printf("  frequency    : %llu Hz\n",
			       (unsigned long long)p->frequency);
		if (p->_present.clock_id)
			printf("  clock-id     : 0x%016llx\n",
			       (unsigned long long)p->clock_id);
		for (unsigned i = 0; i < p->_count.parent_device; i++) {
			struct dpll_pin_parent_device *pd = &p->parent_device[i];
			printf("  parent dpll %u: dir=%s state=%s prio=%u\n",
			       pd->parent_id,
			       pd->_present.direction
				 ? dpll_pin_direction_str(pd->direction) : "?",
			       pd->_present.state
				 ? dpll_pin_state_str(pd->state) : "?",
			       pd->_present.prio ? pd->prio : 0);
		}
		n++;
	}
	if (!n)
		printf("(no DPLL pins registered)\n");

	dpll_pin_get_list_free(pins);
	ynl_sock_destroy(ys);

	return EXIT_SUCCESS;
}

int
main(int argc, char **argv) {
	if (argc > 0 && argv[0])
		opt_progname = argv[0];

	if (argc < 2 || !strcmp(argv[1], "-h") || !strcmp(argv[1], "--help")
	    || !strcmp(argv[1], "help")) {
		usage(argc < 2 ? stderr : stdout);
		return argc < 2 ? EXIT_FAILURE : EXIT_SUCCESS;
	}

	if (argc == 3 && !strcmp(argv[1], "dev") && !strcmp(argv[2], "get"))
		return do_dev_get();
	if (argc == 3 && !strcmp(argv[1], "pin") && !strcmp(argv[2], "get"))
		return do_pin_get();

	warnx("unknown subcommand: %s%s%s",
		argv[1] ? argv[1] : "",
		argc > 2 ? " " : "",
		argc > 2 ? argv[2] : "");
	usage(stderr);

	return EXIT_FAILURE;
}
