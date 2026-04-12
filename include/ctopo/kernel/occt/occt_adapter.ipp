// occt_adapter.ipp — Implementation included at end of occt_adapter.hpp
// Only compiled when CTOPO_HAS_OCCT=1
#ifdef CTOPO_HAS_OCCT

#include <BRepTools.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <TopExp_Explorer.hxx>
#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopAbs_ShapeType.hxx>

namespace ctopo::v1::kernel::occt {

occt_adapter::PointCloud occt_adapter::to_point_cloud(
    const OCCT_Shape& shape) const
{
    PointCloud result;

    // Tessellate if needed (adaptive resolution)
    BRepMesh_IncrementalMesh mesh(shape, 0.1);
    mesh.Perform();

    // Extract vertices from topology
    TopExp_Explorer explorer(shape, TopAbs_ShapeEnum::TopAbs_VERTEX);
    for (; explorer.More(); explorer.Next()) {
        // Vertex extraction would go here
        // For now, this is a skeleton — full implementation in Phase 3
        (void)explorer.Current();
    }
    return result;
}

occt_adapter::TopologySummary occt_adapter::topology_summary(
    const OCCT_Shape& shape) const
{
    TopologySummary summary;

    TopExp_Explorer exp;

    exp.Init(shape, TopAbs_ShapeEnum::TopAbs_VERTEX);
    for (; exp.More(); exp.Next()) ++summary.vertex_count;

    exp.Init(shape, TopAbs_ShapeEnum::TopAbs_EDGE);
    for (; exp.More(); exp.Next()) ++summary.edge_count;

    exp.Init(shape, TopAbs_ShapeEnum::TopAbs_FACE);
    for (; exp.More(); exp.Next()) ++summary.face_count;

    exp.Init(shape, TopAbs_ShapeEnum::TopAbs_SOLID);
    for (; exp.More(); exp.Next()) ++summary.solid_count;

    return summary;
}

} // namespace ctopo::v1::kernel::occt

#endif // CTOPO_HAS_OCCT
