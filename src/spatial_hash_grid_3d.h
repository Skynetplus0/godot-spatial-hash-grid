#ifndef SPATIAL_HASH_GRID_3D_H

#define SPATIAL_HASH_GRID_3D_H

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <unordered_map>
#include <vector>
#include <functional>
#include <cstdint>
#include <queue>
#include <utility>
using namespace std;

namespace godot{

class SpatialHashGrid3D : public Node3D{

    GDCLASS(SpatialHashGrid3D,Node3D);

    private:

        double cell_size=2.0;


        //hash function 

        struct Cell_Hasher{

            size_t operator()(
                const Vector3i &key
            ) const noexcept{

                size_t hx=hash<int32_t>{}(key.x);
                size_t hy=hash<int32_t>{}(key.y);
                size_t hz=hash<int32_t>{}(key.z);


                // Can be change 
                size_t seed=hx;

                seed ^=hy +  0x9e3779b9 + (seed << 6) + (seed >> 2);
                
                seed ^= hz + 0x9e3779b9
                + (seed << 6) + (seed >> 2);

                return seed;

            }

        };

        //base hash table for algorithm
        // store instance id for objects
        unordered_map<Vector3i,vector<uint64_t>,
        Cell_Hasher
        > hashtable;     
        

        //for reaching objects in hashtable
        struct ObjectEntry {

                Vector3i cell_key;
                size_t index;
                        };

        // Object id -> cell Key + index
        unordered_map<uint64_t, ObjectEntry> object_registry;


        void insert_into_cell(
            uint64_t object_id,
            const Vector3i &cell_key
                        );

        void remove_by_id(uint64_t object_id);


        Node3D *get_valid_object(
        uint64_t object_id
        ) const;

        bool get_query_bounds(
            const Vector3 &position,
            double radius,
            Vector3i &min_key,
            Vector3i &max_key
        ) const;


    protected:

        static void _bind_methods();


    public:

        SpatialHashGrid3D();
        ~SpatialHashGrid3D();


        void set_cell_size(double value);
        double get_cell_size() const;


        //convert location to hash key
        Vector3i get_cell_key(const Vector3 &position) const;

        //clean hash table
        void clear_grid();

        //used cell number
        int64_t get_cell_count() const;


        void register_object(Node3D *object);

        void unregister_object(Node3D *object);

        void update_object(Node3D *object);

        bool has_object(Node3D *object) const;

        int64_t get_object_count() const;
        

        // Radius query
        TypedArray<Node3D> query_radius(
            const Vector3 &position,
            double radius,
            int64_t max_neighbors = 0,
            Node3D *exclude = nullptr
        );

        // K-nearest query
        TypedArray<Node3D> query_k_nearest(
            const Vector3 &position,
            double radius,
            int64_t k_nearest,
            Node3D *exclude = nullptr
        );

        // Remove invalid objects
        int64_t cleanup_invalid_objects();

        // Update all registered objects
        void update_all();
        };

}




#endif