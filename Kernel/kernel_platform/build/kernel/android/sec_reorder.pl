#!/usr/bin/perl
# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2023 Samsung Electronics Co., Ltd. All Right Reserved.

# NOTE: 'androidboot.load_modules_parallel=false' is required

use strict;

my @__highest = (
    'sec_boot_stat.ko',
    'sec_log_buf.ko',
    'sec_qc_upload_cause.ko',
    'sec_qc_qcom_reboot_reason.ko',
    'sec_debug.ko',
    'sec_arm64_ap_context.ko',
    'sec_qc_rst_exinfo',
);
my @__lowest = (
    'sec_qc_param.ko',
    'sec_qc_dbg_partition.ko',
);
my %highest = map { $_ => [] } @__highest if $#__highest >= 0;
my %lowest = map { $_ => [] } @__lowest if $#__lowest >= 0;
my @modules;

reorder_main();

sub reorder_main
{
    my $dot_ko;
    my $collected;
    my $fd;

    open($fd, $ARGV[0]);

    while (<$fd>) {
        $dot_ko = $_;
        $dot_ko =~ s/\s*$//;

        $collected = __collect_highest($dot_ko);
        $collected += __collect_lowest($dot_ko);

        if ($collected == 0) {
            push(@modules, $dot_ko);
        }
    }

    close($fd);

    __print_highest();
    __print_modules();
    __print_lowest();
}

sub __collect_highest
{
    my $_dot_ko = $_[0];
    my $path;

    foreach $path (@__highest) {
        if ($_dot_ko =~ /\Q$path\E/) {
            push(@{$highest{$path}}, $_dot_ko);
            return 1;
        }
    }

    return 0;
}

sub __collect_lowest
{
    my $_dot_ko = $_[0];
    my $path;

    foreach $path (@__lowest) {
        if ($_dot_ko =~ /\Q$path\E/) {
            push(@{$lowest{$path}}, $_dot_ko);
            return 1;
        }
    }

    return 0;
}

sub __print_highest
{
    my ($path, $dot_ko);

    foreach $path (@__highest) {
        foreach $dot_ko (@{$highest{$path}}) {
            printf("%s\n", $dot_ko);
        }
    }
}

sub __print_modules
{
    my $dot_ko;

    foreach $dot_ko (@modules) {
        printf("%s\n", $dot_ko);
    }
}

sub __print_lowest
{
    my ($path, $dot_ko);

    foreach $path (@__lowest) {
        foreach $dot_ko (@{$lowest{$path}}) {
            printf("%s\n", $dot_ko);
        }
    }
}
