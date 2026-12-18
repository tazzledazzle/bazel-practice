// Package main: grid-based Euclidean clustering used by the Detector service.
package main

import (
	"math"
	"sort"

	detpb "perception-mono/proto/detectionpb"
	framepb "perception-mono/proto/framepb"
)

// Params controls clustering.
type Params struct {
	CellSize  float64 // xy grid cell edge in metres
	MinPoints int     // clusters smaller than this are discarded as noise
	MinZ      float64 // points at or below this z are treated as ground
}

type cell struct{ x, y int }

// Cluster groups non-ground points into 8-connected occupied grid cells and
// returns one axis-aligned detection per cluster, ordered by id. Output is
// deterministic: ids follow cluster order of first cell in (x, y) sort order.
func Cluster(points []*framepb.Point, p Params) []*detpb.Detection {
	cells := map[cell][]*framepb.Point{}
	for _, pt := range points {
		if float64(pt.Z) <= p.MinZ {
			continue
		}
		c := cell{int(math.Floor(float64(pt.X) / p.CellSize)), int(math.Floor(float64(pt.Y) / p.CellSize))}
		cells[c] = append(cells[c], pt)
	}

	keys := make([]cell, 0, len(cells))
	for c := range cells {
		keys = append(keys, c)
	}
	sort.Slice(keys, func(i, j int) bool {
		if keys[i].x != keys[j].x {
			return keys[i].x < keys[j].x
		}
		return keys[i].y < keys[j].y
	})

	visited := map[cell]bool{}
	var out []*detpb.Detection
	for _, start := range keys {
		if visited[start] {
			continue
		}
		var members []*framepb.Point
		queue := []cell{start}
		visited[start] = true
		for len(queue) > 0 {
			cur := queue[0]
			queue = queue[1:]
			members = append(members, cells[cur]...)
			for dx := -1; dx <= 1; dx++ {
				for dy := -1; dy <= 1; dy++ {
					n := cell{cur.x + dx, cur.y + dy}
					if _, ok := cells[n]; ok && !visited[n] {
						visited[n] = true
						queue = append(queue, n)
					}
				}
			}
		}
		if len(members) < p.MinPoints {
			continue
		}
		out = append(out, boundingDetection(uint32(len(out)+1), members))
	}
	return out
}

func boundingDetection(id uint32, pts []*framepb.Point) *detpb.Detection {
	minP := [3]float32{pts[0].X, pts[0].Y, pts[0].Z}
	maxP := minP
	for _, pt := range pts {
		v := [3]float32{pt.X, pt.Y, pt.Z}
		for i := range v {
			if v[i] < minP[i] {
				minP[i] = v[i]
			}
			if v[i] > maxP[i] {
				maxP[i] = v[i]
			}
		}
	}
	return &detpb.Detection{
		Id:         id,
		PointCount: uint32(len(pts)),
		Center:     &framepb.Point{X: (minP[0] + maxP[0]) / 2, Y: (minP[1] + maxP[1]) / 2, Z: (minP[2] + maxP[2]) / 2},
		Extent:     &framepb.Point{X: maxP[0] - minP[0], Y: maxP[1] - minP[1], Z: maxP[2] - minP[2]},
	}
}
