// ph_ripser.ipp — Pimpl implementation (included at end of ph_ripser.hpp)

#include <algorithm>
#include <limits>
#include <cmath>
#include <numeric>

namespace ctopo::v1 {

    struct RipserPair {
        simplex_id_t birth;
        simplex_id_t death;
        double birth_value;
        double death_value;
        uint8_t dimension;
    };

    template<typename T>
    struct PHEngineRipserImpl {
        std::pmr::memory_resource* mr_;
        std::vector<RipserPair> pairs_;
        static constexpr double epsilon = 1e-6;

        explicit PHEngineRipserImpl(std::pmr::memory_resource* mr)
            : mr_(mr ? mr : default_memory_resource()) {}

        struct DSU {
            std::vector<simplex_id_t> parent_;
            std::vector<std::size_t> rank_;

            DSU(std::size_t n, std::pmr::memory_resource*) : parent_(n), rank_(n, 0) {
                for (std::size_t i = 0; i < n; ++i) parent_[i] = static_cast<simplex_id_t>(i);
            }

            simplex_id_t find(simplex_id_t x) {
                if (parent_[x] != x) parent_[x] = find(parent_[x]);
                return parent_[x];
            }

            bool unite(simplex_id_t a, simplex_id_t b) {
                a = find(a); b = find(b);
                if (a == b) return false;
                if (rank_[a] < rank_[b]) std::swap(a, b);
                parent_[b] = a;
                if (rank_[a] == rank_[b]) ++rank_[a];
                return true;
            }
        };

        void compute_H0(SimplexTree<T>* tree, std::vector<RipserPair>& pairs) {
            auto vertices = tree->by_dimension(0);
            std::size_t num_vertices = vertices.size();
            if (num_vertices == 0) return;

            struct EdgeWithFilt { simplex_id_t id, v0, v1; double filt; };
            std::vector<EdgeWithFilt> edges;
            for (simplex_id_t eid : tree->by_dimension(1)) {
                auto verts = tree->get_simplex_vertices(eid);
                if (verts.size() == 2) {
                    edges.push_back({eid, verts[0], verts[1], tree->get_filtration_value(eid)});
                }
            }

            std::sort(edges.begin(), edges.end(),
                      [](const EdgeWithFilt& a, const EdgeWithFilt& b) { return a.filt < b.filt; });

            DSU dsu(num_vertices, mr_);
            for (const auto& e : edges) {
                if (dsu.unite(e.v0, e.v1)) {
                    pairs.push_back({e.id, static_cast<simplex_id_t>(-1), 0.0, e.filt, 0});
                }
            }
        }

        // Standard PH reduction with clearing (Ripser-style sparse reduction):
        // For each column j in order of increasing filtration value:
        //   1. If column j is empty: continue (skip)
        //   2. Reduce column j by prior columns:
        //      - Find pivot = leftmost (smallest row index) nonzero entry in column j
        //      - While pivot exists in some prior column pc:
        //        - Add column pc to column j (F2 addition = XOR)
        //        - Find new pivot in column j
        //   3. If column j is empty after reduction: no pair (transient cycle)
        //   4. Else: pivot found at row r
        //      - Record pair (birth_filtration=r's filtration, death_filtration=j's filtration) with dim=1
        //      - For every prior column pc where column pc has pivot at row r:
        //        - Add column j to column pc (clearing pivot r from pc)
        //      - Mark column j as zero (already paired)
        void compute_H1(SimplexTree<T>* tree, std::vector<RipserPair>& pairs) {
            std::size_t n = tree->get_simplex_count();
            if (n == 0) return;

            // Build boundary matrix columns
            // For each edge (dim 1 simplex), column has entries for its 2 boundary vertices
            std::vector<std::vector<std::pair<simplex_id_t, double>>> columns(n);
            std::vector<double> col_filt(n);

            for (simplex_id_t col = 0; col < n; ++col) {
                col_filt[col] = tree->get_filtration_value(col);
                if (tree->get_simplex_dimension(col) == 1) {
                    auto verts = tree->get_simplex_vertices(col);
                    if (verts.size() == 2) {
                        // Boundary of edge (v0,v1) is {v0, v1}
                        columns[col] = {{verts[0], 1.0}, {verts[1], 1.0}};
                    }
                }
            }

            // Get order: columns sorted by filtration value ascending
            std::vector<simplex_id_t> order(n);
            std::iota(order.begin(), order.end(), 0);
            std::sort(order.begin(), order.end(),
                      [&col_filt](simplex_id_t a, simplex_id_t b) {
                          if (col_filt[a] == col_filt[b]) return a < b;
                          return col_filt[a] < col_filt[b];
                      });

            // Track which columns are already paired/zero
            std::vector<bool> is_zero(n, false);

            // For each column j in order
            for (simplex_id_t j : order) {
                if (tree->get_simplex_dimension(j) != 1) continue;
                if (is_zero[j]) continue;
                if (columns[j].empty()) continue;

                // Step 1: Reduce column j against prior columns
                // Find pivot in column j, if it exists in prior column, add prior to j
                bool reduced = true;
                while (reduced && !columns[j].empty()) {
                    reduced = false;
                    simplex_id_t pivot_row = columns[j][0].first; // Leftmost (smallest row index)

                    // Search prior columns for one with same pivot
                    for (simplex_id_t pc : order) {
                        if (pc == j) break;  // Only look at prior columns
                        if (is_zero[pc]) continue;
                        if (columns[pc].empty()) continue;

                        if (columns[pc][0].first == pivot_row) {
                            // Reduce: add column pc to column j (F2 = XOR)
                            // For each entry in pc, toggle in j
                            for (auto [row, val] : columns[pc]) {
                                auto it = std::find_if(columns[j].begin(), columns[j].end(),
                                    [row](auto& e){ return e.first == row; });
                                if (it != columns[j].end()) {
                                    columns[j].erase(it);
                                } else {
                                    columns[j].push_back({row, val});
                                }
                            }
                            // Sort j to maintain leftmost invariant
                            std::sort(columns[j].begin(), columns[j].end(),
                                [](auto& a, auto& b){ return a.first < b.first; });
                            reduced = true;
                            break;  // Restart with new column j
                        }
                    }
                }

                // Step 2: If column j is empty after reduction, no pair (transient)
                if (columns[j].empty()) continue;

                // Step 3: Column j has pivot at pivot_row - record pair
                simplex_id_t pivot_row = columns[j][0].first;
                // KEY FIX: Use tree->get_filtration_value(pivot_row) NOT col_filt[pivot_row]
                // pivot_row is a simplex_id (vertex index), col_filt[pivot_row] gives column filtration
                // For a vertex (dim 0), birth filtration is 0. For an edge, it's the edge weight.
                double birth_val = tree->get_filtration_value(pivot_row);
                double death_val = col_filt[j];  // Column j's filtration = death

                if (death_val > birth_val) {
                    pairs.push_back({pivot_row, j, birth_val, death_val, 1});
                }

                // Step 4: Clearing optimization - add column j to all prior columns with same pivot
                for (simplex_id_t pc : order) {
                    if (pc == j) break;
                    if (is_zero[pc]) continue;
                    if (columns[pc].empty()) continue;
                    if (columns[pc][0].first == pivot_row) {
                        // Add column j to column pc (F2)
                        for (auto [row, val] : columns[j]) {
                            auto it = std::find_if(columns[pc].begin(), columns[pc].end(),
                                [row](auto& e){ return e.first == row; });
                            if (it != columns[pc].end()) {
                                columns[pc].erase(it);
                            } else {
                                columns[pc].push_back({row, val});
                            }
                        }
                        std::sort(columns[pc].begin(), columns[pc].end(),
                            [](auto& a, auto& b){ return a.first < b.first; });
                        if (columns[pc].empty()) {
                            is_zero[pc] = true;
                        }
                    }
                }

                // Mark column j as zero (paired)
                is_zero[j] = true;
            }
        }

        diagram_handle compute_homology_internal(const filtration_handle& filt) {
            pairs_.clear();

            auto& h = filt.impl();
            SimplexTree<T>* tree = h.tree_;
            if (!tree) return diagram_handle(mr_);

            // Create PersistenceDiagram to collect pairs with dimension
            PersistenceDiagram diagram(mr_);

            compute_H0(tree, pairs_);
            // Add H0 pairs with dimension=0
            for (auto& p : pairs_) {
                diagram.add_pair(p.birth_value, p.death_value, 0);
            }

            pairs_.clear();
            compute_H1(tree, pairs_);
            // Add H1 pairs with dimension=1
            for (auto& p : pairs_) {
                diagram.add_pair(p.birth_value, p.death_value, 1);
            }

            auto result = diagram_handle(mr_);
            // Copy diagram into result's diagram_handle_impl
            result.impl().diagram_ = std::move(diagram);
            return result;
        }
    };

    template<typename T>
    PHEngineRipser<T>::PHEngineRipser(std::pmr::memory_resource* mr)
        : pImpl_(std::make_unique<PHEngineRipserImpl<T>>(mr)) {}

    template<typename T>
    diagram_handle PHEngineRipser<T>::compute_homology(const filtration_handle& filt) {
        return pImpl_->compute_homology_internal(filt);
    }

    template<typename T>
    std::vector<std::pair<double, double>> PHEngineRipser<T>::get_persistence_pairs() const {
        // Note: PHEngineRipser keeps no diagram state between calls
        // Clients should call compute_homology() and use the returned diagram_handle
        return {};
    }

} // namespace ctopo::v1