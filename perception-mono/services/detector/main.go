// detector: gRPC service that clusters a lidar Frame into object Detections.
package main

import (
	"context"
	"flag"
	"log"
	"net"
	"os"
	"os/signal"
	"syscall"

	"google.golang.org/grpc"
	"google.golang.org/grpc/codes"
	"google.golang.org/grpc/status"

	detpb "perception-mono/proto/detectionpb"
	svcpb "perception-mono/proto/detectorpb"
	framepb "perception-mono/proto/framepb"
)

var (
	addr      = flag.String("addr", ":50051", "listen address")
	cellSize  = flag.Float64("cell_size", 1.0, "clustering grid cell size (m)")
	minPoints = flag.Int("min_points", 3, "minimum points per detection")
	minZ      = flag.Float64("min_z", 0.1, "points at/below this z are ground")
)

type server struct {
	svcpb.UnimplementedDetectorServer
	params Params
}

func (s *server) Detect(ctx context.Context, f *framepb.Frame) (*detpb.DetectionList, error) {
	if f == nil || len(f.Points) == 0 {
		return nil, status.Error(codes.InvalidArgument, "frame has no points")
	}
	if err := ctx.Err(); err != nil {
		return nil, status.FromContextError(err).Err()
	}
	return &detpb.DetectionList{
		FrameId:    f.FrameId,
		Detections: Cluster(f.Points, s.params),
	}, nil
}

func main() {
	flag.Parse()
	lis, err := net.Listen("tcp", *addr)
	if err != nil {
		log.Fatalf("listen %s: %v", *addr, err)
	}
	gs := grpc.NewServer()
	svcpb.RegisterDetectorServer(gs, &server{params: Params{CellSize: *cellSize, MinPoints: *minPoints, MinZ: *minZ}})

	go func() {
		sig := make(chan os.Signal, 1)
		signal.Notify(sig, syscall.SIGINT, syscall.SIGTERM)
		<-sig
		log.Println("shutting down")
		gs.GracefulStop()
	}()

	log.Printf("detector listening on %s", lis.Addr())
	if err := gs.Serve(lis); err != nil {
		log.Fatalf("serve: %v", err)
	}
}
