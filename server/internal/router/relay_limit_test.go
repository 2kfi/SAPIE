package router

import (
	"sync"
	"sync/atomic"
	"testing"
	"time"

	"github.com/sapie/sapie/server/internal/auth"
	"github.com/sapie/sapie/server/internal/protocol"
)

type relayLimitClock struct {
	mu  sync.Mutex
	now time.Time
}

func newRelayLimitClock(now time.Time) *relayLimitClock {
	return &relayLimitClock{now: now}
}

func (c *relayLimitClock) Now() time.Time {
	c.mu.Lock()
	defer c.mu.Unlock()
	return c.now
}

func (c *relayLimitClock) Set(now time.Time) {
	c.mu.Lock()
	c.now = now
	c.mu.Unlock()
}

type relayCounterPeer struct {
	frames atomic.Int64
	data   atomic.Int64
}

func (p *relayCounterPeer) Send(frame *protocol.Frame) error {
	p.frames.Add(1)
	msg := frame.GetSteam()
	if msg == nil {
		return nil
	}
	switch payload := msg.Messages.(type) {
	case *protocol.Common_Message_NetworkingSockets:
		if payload.NetworkingSockets.GetType() == protocol.Networking_Sockets_DATA {
			p.data.Add(1)
		}
	case *protocol.Common_Message_NetworkingMessages:
		if payload.NetworkingMessages.GetType() == protocol.Networking_Messages_DATA {
			p.data.Add(1)
		}
	}
	return nil
}

type relayLimitLookup map[uint64]Peer

func (l relayLimitLookup) PeerFor(id uint64) (Peer, bool) {
	peer, ok := l[id]
	return peer, ok
}

func newRelayLimitRouter(clock func() time.Time, peer Peer) *Router {
	r := NewWithResolver(relayLimitLookup{2: peer}, p2pResolver())
	r.SetRelayLimiter(auth.NewLimiter(clock))
	return r
}

func TestRelayPacketLimitAllowsCapacityAndDropsRepeatedOverflow(t *testing.T) {
	start := time.Unix(1000, 500_000_000)
	clock := newRelayLimitClock(start)
	peer := &relayCounterPeer{}
	r := newRelayLimitRouter(clock.Now, peer)

	// Normal relay traffic can use both supported DATA envelope types.
	for i := 0; i < RelayPacketLimit/2; i++ {
		r.Route(1, socketMsg(2, protocol.Networking_Sockets_DATA))
		r.Route(1, messagesMsg(2, protocol.Networking_Messages_DATA))
	}
	if got := peer.data.Load(); got != RelayPacketLimit {
		t.Fatalf("relayed within limit = %d, want %d", got, RelayPacketLimit)
	}

	captureLogs(t, func() {
		for i := 0; i < 25; i++ {
			r.Route(1, socketMsg(2, protocol.Networking_Sockets_DATA))
			r.Route(1, messagesMsg(2, protocol.Networking_Messages_DATA))
		}
	})
	if got := peer.data.Load(); got != RelayPacketLimit {
		t.Fatalf("repeated overflow relayed %d DATA frames, want %d", got, RelayPacketLimit)
	}
}

func TestRelayPacketLimitDoesNotExpireAtSecondBoundary(t *testing.T) {
	start := time.Unix(1000, 900_000_000)
	clock := newRelayLimitClock(start)
	peer := &relayCounterPeer{}
	r := newRelayLimitRouter(clock.Now, peer)

	for i := 0; i < RelayPacketLimit; i++ {
		r.Route(1, socketMsg(2, protocol.Networking_Sockets_DATA))
	}
	if got := peer.data.Load(); got != RelayPacketLimit {
		t.Fatalf("initial relay count = %d, want %d", got, RelayPacketLimit)
	}

	// Move across the Unix-second boundary without advancing the one-second
	// sliding window. The full bucket must still reject this packet.
	clock.Set(start.Add(100 * time.Millisecond))
	captureLogs(t, func() {
		r.Route(1, socketMsg(2, protocol.Networking_Sockets_DATA))
	})
	if got := peer.data.Load(); got != RelayPacketLimit {
		t.Fatalf("relay count after 100ms = %d, want %d", got, RelayPacketLimit)
	}

	// The first batch expires at the exact one-second boundary.
	clock.Set(start.Add(RelayWindow))
	r.Route(1, socketMsg(2, protocol.Networking_Sockets_DATA))
	if got := peer.data.Load(); got != RelayPacketLimit+1 {
		t.Fatalf("relay count at window boundary = %d, want %d", got, RelayPacketLimit+1)
	}
}

func TestRelayPacketLimitConcurrentSubmissionsStayWithinCapacity(t *testing.T) {
	clock := newRelayLimitClock(time.Unix(2000, 500_000_000))
	peer := &relayCounterPeer{}
	r := newRelayLimitRouter(clock.Now, peer)

	const (
		workers = 32
		perWork = 64
	)
	var wg sync.WaitGroup
	captureLogs(t, func() {
		for worker := 0; worker < workers; worker++ {
			wg.Add(1)
			go func() {
				defer wg.Done()
				for i := 0; i < perWork; i++ {
					r.Route(1, socketMsg(2, protocol.Networking_Sockets_DATA))
				}
			}()
		}
		wg.Wait()
	})

	if got := peer.data.Load(); got != RelayPacketLimit {
		t.Fatalf("concurrent relay submissions delivered %d frames, want exactly %d", got, RelayPacketLimit)
	}
}
