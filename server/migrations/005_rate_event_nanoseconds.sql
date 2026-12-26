-- rate_events originally stored whole Unix seconds. Store nanoseconds so
-- sub-second sliding windows (notably the one-second P2P relay limit) retain
-- events across wall-clock second boundaries. This is idempotent: Unix-ns
-- timestamps are already much larger than the Unix-seconds range.
UPDATE rate_events
SET at = at * 1000000000
WHERE at BETWEEN 1 AND 9223372036;
