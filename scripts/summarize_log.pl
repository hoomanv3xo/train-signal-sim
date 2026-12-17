#!/usr/bin/env perl
# summarize_log.pl - quick summary of a train_sim CSV log.
#
# Usage: perl scripts/summarize_log.pl fault_run.csv
#
# Prints: number of ticks, how often each signal colour was shown,
# which blocks had a failed sensor and for how many ticks, and how many
# ticks each block was occupied.
use strict;
use warnings;

my $path = shift @ARGV or die "usage: $0 <log.csv>\n";
open(my $fh, '<', $path) or die "cannot open $path: $!\n";

my $header = <$fh>;    # skip "tick,block,train,sensor,signal"
my (%ticks, %aspects, %faultTicks, %busyTicks);

while (my $line = <$fh>) {
    chomp $line;
    my ($tick, $block, $train, $sensor, $signal) = split /,/, $line, -1;
    $ticks{$tick} = 1;
    $aspects{$signal}++;
    $faultTicks{$block}++ if $sensor eq 'FAULT';
    $busyTicks{$block}++  if $train ne '';
}
close $fh;

printf "Ticks logged: %d\n", scalar keys %ticks;

print "Signal aspects shown (block-ticks):\n";
printf "  %-6s %d\n", $_, ($aspects{$_} // 0) for qw(GREEN YELLOW RED);

if (%faultTicks) {
    print "Sensor faults:\n";
    printf "  block %d: %d ticks\n", $_, $faultTicks{$_}
        for sort { $a <=> $b } keys %faultTicks;
} else {
    print "Sensor faults: none\n";
}

print "Occupied ticks per block:\n";
printf "  block %d: %d\n", $_, $busyTicks{$_} for sort { $a <=> $b } keys %busyTicks;
