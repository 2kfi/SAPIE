package auth

import (
	"sync"
	"sync/atomic"
	"testing"
	"time"
)

type limiterTestClock struct {
	mu  sync.Mutex
	now time.Time
}

func newLimiterTestClock(now time.Time) *limiterTestClock {
	return &limiterTestClock{now: now}
}

func (c *limiterTestClock) Now() time.Time {
	c.mu.Lock()
	defer c.mu.Unlock()
	return c.now
}

func (c *limiterTestClock) Set(now time.Time) {
	c.mu.Lock()
	c.now = now
	c.mu.Unlock()
}

func TestAllowAndRecordBucketKeepsSubsecondWindowPrecision(t *testing.T) {
	start := time.Unix(1000, 900_000_000)
	clock := newLimiterTestClock(start)
	limiter := NewLimiter(clock.Now)

	for i := 0; i < 200; i++ {
		allowed, err := limiter.AllowAndRecordBucket("relay:1", 200, time.Second)
		if err != nil {
			t.Fatal(err)
		}
		if !allowed {
			t.Fatalf("packet %d was rejected below the limit", i+1)
		}
	}

	// Crossing a Unix-second boundary must not expire events that are only
	// 100ms old. Whole-second timestamps incorrectly discarded this bucket.
	clock.Set(start.Add(100 * time.Millisecond))
	if allowed, err := limiter.AllowAndRecordBucket("relay:1", 200, time.Second); err != nil {
		t.Fatal(err)
	} else if allowed {
		t.Fatal("packet was accepted before the full one-second window elapsed")
	}

	// At the exact boundary the original events are outside the strict
	// sliding window, so capacity is available again.
	clock.Set(start.Add(time.Second))
	if allowed, err := limiter.AllowAndRecordBucket("relay:1", 200, time.Second); err != nil {
		t.Fatal(err)
	} else if !allowed {
		t.Fatal("packet was rejected at the exact capacity boundary")
	}
}

func TestAllowAndRecordBucketEnforcesLimitConcurrently(t *testing.T) {
	clock := newLimiterTestClock(time.Unix(2000, 500_000_000))
	limiter := NewLimiter(clock.Now)

	const (
		workers = 24
		perWork = 40
		limit   = 200
	)
	var wg sync.WaitGroup
	var allowed atomic.Int64
	errs := make(chan error, workers*perWork)

	for worker := 0; worker < workers; worker++ {
		wg.Add(1)
		go func() {
			defer wg.Done()
			for i := 0; i < perWork; i++ {
				ok, err := limiter.AllowAndRecordBucket("relay:concurrent", limit, time.Second)
				if err != nil {
					errs <- err
					continue
				}
				if ok {
					allowed.Add(1)
				}
			}
		}()
	}
	wg.Wait()
	close(errs)

	for err := range errs {
		t.Error(err)
	}
	if got := allowed.Load(); got != limit {
		t.Fatalf("accepted %d concurrent events, want exactly %d", got, limit)
	}
}
