package state

import (
	"path/filepath"
	"sync"
	"sync/atomic"
	"testing"
	"time"
)

func TestAllowRateEventIsAtomicAndUsesNanosecondWindow(t *testing.T) {
	path := filepath.Join(t.TempDir(), "rates.db")
	store, err := Open(path)
	if err != nil {
		t.Fatal(err)
	}
	otherStore, err := Open(path)
	if err != nil {
		store.db.Close()
		t.Fatal(err)
	}
	defer store.db.Close()
	defer otherStore.db.Close()
	stores := []*Store{store, otherStore}

	start := time.Unix(1000, 900_000_000)
	const (
		workers = 24
		perWork = 40
		limit   = 200
	)
	var wg sync.WaitGroup
	var accepted atomic.Int64
	errs := make(chan error, workers*perWork)

	for worker := 0; worker < workers; worker++ {
		currentStore := stores[worker%len(stores)]
		wg.Add(1)
		go func() {
			defer wg.Done()
			for i := 0; i < perWork; i++ {
				ok, err := currentStore.AllowRateEvent("relay:db-concurrent", limit, start.Add(-time.Second).UnixNano(), start.UnixNano())
				if err != nil {
					errs <- err
					continue
				}
				if ok {
					accepted.Add(1)
				}
			}
		}()
	}
	wg.Wait()
	close(errs)
	for err := range errs {
		t.Error(err)
	}
	if got := accepted.Load(); got != limit {
		t.Fatalf("SQLite accepted %d concurrent events, want exactly %d", got, limit)
	}
	if got, err := store.RateCount("relay:db-concurrent", start.Add(-time.Second).UnixNano()); err != nil {
		t.Fatal(err)
	} else if got != limit {
		t.Fatalf("stored relay events = %d, want %d", got, limit)
	}

	// A packet 100ms after the start remains inside a one-second window,
	// despite crossing the integer Unix-second boundary.
	boundary := time.Unix(3000, 900_000_000)
	if ok, err := store.AllowRateEvent("relay:boundary", 1, boundary.Add(-time.Second).UnixNano(), boundary.UnixNano()); err != nil {
		t.Fatal(err)
	} else if !ok {
		t.Fatal("initial boundary event was rejected")
	}
	near := boundary.Add(100 * time.Millisecond)
	if ok, err := store.AllowRateEvent("relay:boundary", 1, near.Add(-time.Second).UnixNano(), near.UnixNano()); err != nil {
		t.Fatal(err)
	} else if ok {
		t.Fatal("SQLite expired an event before its one-second window elapsed")
	}
}

func TestOpenMigratesLegacyRateEventSecondsToNanoseconds(t *testing.T) {
	path := filepath.Join(t.TempDir(), "legacy.db")
	store, err := Open(path)
	if err != nil {
		t.Fatal(err)
	}
	if _, err := store.db.Exec(`INSERT INTO rate_events (bucket, at) VALUES (?, ?)`, "legacy", int64(1000)); err != nil {
		t.Fatal(err)
	}
	if err := store.db.Close(); err != nil {
		t.Fatal(err)
	}

	store, err = Open(path)
	if err != nil {
		t.Fatal(err)
	}
	defer store.db.Close()

	var got int64
	if err := store.db.QueryRow(`SELECT at FROM rate_events WHERE bucket = ?`, "legacy").Scan(&got); err != nil {
		t.Fatal(err)
	}
	if want := int64(1000 * 1_000_000_000); got != want {
		t.Fatalf("migrated event timestamp = %d, want %d", got, want)
	}
}
