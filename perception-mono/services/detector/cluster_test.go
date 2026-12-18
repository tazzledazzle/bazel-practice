package main

import (
	"testing"

	framepb "perception-mono/proto/framepb"
)

func pt(x, y, z float32) *framepb.Point { return &framepb.Point{X: x, Y: y, Z: z} }

var params = Params{CellSize: 1.0, MinPoints: 3, MinZ: 0.1}

func TestClusterSeparatesDistantObjects(t *testing.T) {
	pts := []*framepb.Point{
		pt(0.1, 0.1, 1), pt(0.5, 0.5, 1), pt(1.2, 0.5, 1), // object A (adjacent cells connect)
		pt(20, 20, 1), pt(20.4, 20.2, 1), pt(20.8, 20.9, 1), // object B
	}
	got := Cluster(pts, params)
	if len(got) != 2 {
		t.Fatalf("want 2 detections, got %d", len(got))
	}
	for _, d := range got {
		if d.PointCount != 3 {
			t.Errorf("detection %d: want 3 points, got %d", d.Id, d.PointCount)
		}
	}
	if got[0].Id != 1 || got[1].Id != 2 {
		t.Errorf("ids not sequential: %d, %d", got[0].Id, got[1].Id)
	}
}

func TestClusterDropsGroundAndNoise(t *testing.T) {
	pts := []*framepb.Point{
		pt(0, 0, 0.0), pt(0.1, 0.1, 0.05), pt(0.2, 0.2, 0.1), // ground
		pt(10, 10, 1), pt(10.1, 10.1, 1), // only 2 points -> noise
	}
	if got := Cluster(pts, params); len(got) != 0 {
		t.Fatalf("want none, got %d", len(got))
	}
}

func TestClusterBoundingBox(t *testing.T) {
	pts := []*framepb.Point{pt(1, 1, 1), pt(2, 1, 2), pt(1.5, 1.5, 3)}
	got := Cluster(pts, params)
	if len(got) != 1 {
		t.Fatalf("want 1, got %d", len(got))
	}
	d := got[0]
	if d.Extent.X != 1 || d.Extent.Y != 0.5 || d.Extent.Z != 2 {
		t.Errorf("extent = %v", d.Extent)
	}
	if d.Center.X != 1.5 || d.Center.Z != 2 {
		t.Errorf("center = %v", d.Center)
	}
}

func TestClusterEmpty(t *testing.T) {
	if got := Cluster(nil, params); len(got) != 0 {
		t.Fatalf("want none, got %d", len(got))
	}
}
