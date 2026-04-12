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
        std::vector<std::pair<double, double>> persistence_pairs_;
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

        // Standard PH reduction:
        // For each column in order, reduce until no more matches.
        // After reduction:
        //   - If column is empty: cycle was transient, no pair
        //   - If column survives: record ONE pair (birth at pivot's filtration, death at column's filtration)
        void compute_H1(SimplexTree<T>* tree, std::vector<RipserPair>& pairs) {
            std::size_t n = tree->get_simplex_count();
            if (n == 0) return;

            std::vector<std::vector<std::pair<simplex_id_t, double>>> columns(n);
            std::vector<double> col_filt(n);

            for (simplex_id_t col = 0; col < n; ++col) {
                col_filt[col] = tree->get_filtration_value(col);
                if (tree->get_simplex_dimension(col) == 1) {
                    auto verts = tree->get_simplex_vertices(col);
                    if (verts.size() == 2) {
                        columns[col] = {{verts[0], 1.0}, {verts[1], 1.0}};
                    }
                }
            }

            std::vector<simplex_id_t> order(n);
            std::iota(order.begin(), order.end(), 0);
            std::sort(order.begin(), order.end(),
                     [&col_filt](simplex_id_t a, simplex_id_t b) { return col_filt[a] < col_filt[b]; });

            std::vector<bool> is_zero(n, false);

            for (simplex_id_t col_idx : order) {
                if (tree->get_simplex_dimension(col_idx) != 1) continue;
                if (is_zero[col_idx]) continue;
                if (columns[col_idx].empty()) continue;

                auto& column = columns[col_idx];

                // Reduce until no more matches
                bool reduced = true;
                while (reduced && !column.empty()) {
                    reduced = false;
                    simplex_id_t pivot = column[0].first;

                    for (simplex_id_t pc : order) {
                        if (pc == col_idx) break;
                        if (is_zero[pc]) continue;
                        if (columns[pc].empty()) continue;

                        if (columns[pc][0].first == pivot) {
                            // Reduce column by pc (F2 addition)
                            for (auto [r, v] : columns[pc]) {
                                auto it = std::find_if(column.begin(), column.end(),
                                    [r](auto& e){ return e.first == r; });
                                if (it != column.end()) column.erase(it);
                                else column.push_back({r, v});
                            }
                            std::sort(column.begin(), column.end(),
                                [](auto& a, auto& b){ return a.first < b.first; });

                            // Zap pc
                            columns[pc].clear();
                            is_zero[pc] = true;
                            reduced = true;
                            break;
                        }
                    }
                }

                // After all reduction: if column is empty, no pair (cycle was transient)
                // If column survived, record ONE pair
                if (column.empty()) continue;

                simplex_id_t pivot_row = column[0].first;
                double birth_val = col_filt[pivot_row];
                double death_val = col_filt[col_idx];

                if (death_val > birth_val) {
                    pairs.push_back({pivot_row, col_idx, birth_val, death_val, 1});
                }

                // Zap pivot row in all other columns
                for (simplex_id_t other : order) {
                    if (other == col_idx) continue;
                    if (columns[other].empty()) continue;
                    auto& oth = columns[other];
                    oth.erase(
                        std::remove_if(oth.begin(), oth.end(),
                            [pivot_row](auto& e){ return e.first == pivot_row; }),
                        oth.end());
                }
            }
        }

        diagram_handle compute_homology_internal(const filtration_handle& filt) {
            pairs_.clear();
            persistence_pairs_.clear();

            auto& h = filt.impl();
            SimplexTree<T>* tree = h.tree_;
            if (!tree) return diagram_handle(mr_);

            compute_H0(tree, pairs_);
            compute_H1(tree, pairs_);

            for (auto& p : pairs_) {
                persistence_pairs_.push_back({p.birth_value, p.death_value});
            }

            auto result = diagram_handle(mr_);
            result.impl().pairs_ = persistence_pairs_;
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
        return pImpl_->persistence_pairs_;
    }

} // namespace ctopo::v1