
#include "spatial_hash_grid_3d.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/core/object.hpp>

#include <cmath>
#include <limits>
#include <algorithm>


using namespace std;
using namespace godot;


SpatialHashGrid3D::SpatialHashGrid3D(){


}

SpatialHashGrid3D::~SpatialHashGrid3D(){


}


void SpatialHashGrid3D::set_cell_size(double value){

    if(!isfinite(value)  || value <=0.0)
    {
        UtilityFunctions::push_error(
            "Cell size must be finite and positive"
        );
        return; 
    }
    if (cell_size==value){
        return;
    }

    if(!hashtable.empty()){
        UtilityFunctions::push_error(
            "Clear the grid before changing cell size"
        );
        return;
    }

    cell_size=value;
}

double SpatialHashGrid3D::get_cell_size() const{

    return cell_size;

}

void SpatialHashGrid3D::clear_grid() {

    hashtable.clear();
    object_registry.clear();
}


//convert word positions to grid coordinates
Vector3i SpatialHashGrid3D::get_cell_key(
    const Vector3 &position
) const {

    return Vector3i(

        static_cast<int32_t>(
            floor(position.x / cell_size)
        ),

        static_cast<int32_t>(
            floor(position.y / cell_size)
        ),

        static_cast<int32_t>(
            floor(position.z / cell_size)
        )

    );
}


//returns used cell count
int64_t SpatialHashGrid3D::get_cell_count() const {

    return static_cast<int64_t>(
        hashtable.size()
    );
}



void SpatialHashGrid3D::insert_into_cell(
    uint64_t object_id,
    const Vector3i &cell_key
) {

    // if cell exist take , not create
    auto &objects = hashtable[cell_key];

    // new object index
    size_t index = objects.size();

    // add object 
    objects.push_back(object_id);

    // update second hash table
    object_registry[object_id] = {
        cell_key,
        index
    };
}


void SpatialHashGrid3D::register_object(
    Node3D *object
) {

    if (object == nullptr) {
        return;
    }

    if (!object->is_inside_tree()) {
        return;
    }

    uint64_t object_id =
        object->get_instance_id();

    // if exist continue
    if (
        object_registry.find(object_id)
        != object_registry.end()
    ) {
        return;
    }

    Vector3i cell_key = get_cell_key(
        object->get_global_position()
    );


    insert_into_cell(object_id, cell_key);
}



void SpatialHashGrid3D::remove_by_id(
    uint64_t object_id
) {

    // find object in second hash table
    auto registry_it =
        object_registry.find(object_id);

    // if not inside return
    if (registry_it == object_registry.end()) {
        return;
    }

    // Object's cell and index info
    Vector3i cell_key =
        registry_it->second.cell_key;

    size_t index =
        registry_it->second.index;

    // find in first hash table
    auto cell_it = hashtable.find(cell_key);


    if (cell_it == hashtable.end()) {

        object_registry.erase(registry_it);

        return;
    }

    // Hücredeki nesnelerin dizisi
    auto &objects = cell_it->second;

    
    uint64_t last_id = objects.back();

    // deleted if not last element 
    if (index != objects.size() - 1) {

        // carry deleted to end of vector
        objects[index] = last_id;

        // update carried object index
        object_registry.at(last_id).index = index;
    }

    // remove last deleted
    objects.pop_back();

    // erase register
    object_registry.erase(registry_it);

    // if cell remain empty erase it
    if (objects.empty()) {

        hashtable.erase(cell_it);
    }
}


void SpatialHashGrid3D::unregister_object(
    Node3D *object
) {

    if (object == nullptr) {
        return;
    }

    remove_by_id(object->get_instance_id());
}







void SpatialHashGrid3D::update_object(
    Node3D *object
) {

    if (object == nullptr) {
        return;
    }

    if (!object->is_inside_tree()) {
        return;
    }

    uint64_t object_id =
        object->get_instance_id();

    auto registry_it =
        object_registry.find(object_id);

    // if not registered register it
    if (registry_it == object_registry.end()) {

        register_object(object);

        return;
    }

    Vector3i old_key =
        registry_it->second.cell_key;

    Vector3i new_key = get_cell_key(
        object->get_global_position()
    );

    
    if (old_key == new_key) {
        return;
    }

    // remove old cell
    remove_by_id(object_id);

    // add new cell
    insert_into_cell(object_id, new_key);
}


bool SpatialHashGrid3D::has_object(
    Node3D *object
) const {

    if (object == nullptr) {
        return false;
    }

    return object_registry.find(
        object->get_instance_id()
    ) != object_registry.end();
}




int64_t SpatialHashGrid3D::get_object_count() const {

    return static_cast<int64_t>(
        object_registry.size()
    );
}


Node3D *SpatialHashGrid3D::get_valid_object(
    uint64_t object_id
) const {

    Object *object =
        ObjectDB::get_instance(object_id);

    if (object == nullptr) {
        return nullptr;
    }

    Node3D *node =
        Object::cast_to<Node3D>(object);

    if (node == nullptr) {
        return nullptr;
    }

    if (node->is_queued_for_deletion()) {
        return nullptr;
    }

    if (!node->is_inside_tree()) {
        return nullptr;
    }

    return node;
}



bool SpatialHashGrid3D::get_query_bounds(
    const Vector3 &position,
    double radius,
    Vector3i &min_key,
    Vector3i &max_key
) const {

    if (!isfinite(radius) || radius < 0.0) {
        return false;
    }

    const double lower =
        numeric_limits<int32_t>::min();

    const double upper =
        numeric_limits<int32_t>::max();

    const double coordinates[3] = {
        position.x,
        position.y,
        position.z
    };

    for (int axis = 0; axis < 3; ++axis) {

        double lo = std::floor(
            (coordinates[axis] - radius) / cell_size
        );

        double hi = std::floor(
            (coordinates[axis] + radius) / cell_size
        );

        if (
            !isfinite(lo) ||
            !isfinite(hi) ||
            lo < lower ||
            hi > upper
        ) {
            return false;
        }

        min_key[axis] = static_cast<int32_t>(lo);

        max_key[axis] = static_cast<int32_t>(hi);
    }

    return true;
}



TypedArray<Node3D> SpatialHashGrid3D::query_radius(
    const Vector3 &position,
    double radius,
    int64_t max_neighbors,
    Node3D *exclude
) {

    TypedArray<Node3D> result;

    if (max_neighbors < 0) {
        return result;
    }

    if (hashtable.empty()) {
        return result;
    }

    Vector3i min_key;
    Vector3i max_key;

    if (!get_query_bounds(
        position,
        radius,
        min_key,
        max_key
    )) {
        return result;
    }

    const double radius_squared =
        radius * radius;

    const uint64_t exclude_id =
        exclude != nullptr
        ? exclude->get_instance_id()
        : 0;

    //scanned cells
    const double cell_volume =
        static_cast<double>(
            static_cast<int64_t>(max_key.x)
            - min_key.x + 1
        )
        *
        static_cast<double>(
            static_cast<int64_t>(max_key.y)
            - min_key.y + 1
        )
        *
        static_cast<double>(
            static_cast<int64_t>(max_key.z)
            - min_key.z + 1
        );

    // Bir hücrenin nesnelerini kontrol et
    auto scan_cell =
        [&](const std::vector<uint64_t> &objects)
        -> bool {

        for (uint64_t object_id : objects) {

            if (object_id == exclude_id) {
                continue;
            }

            Node3D *object =
                get_valid_object(object_id);

            if (object == nullptr) {
                continue;
            }

            const double distance_squared =
                position.distance_squared_to(
                    object->get_global_position()
                );

            if (distance_squared <= radius_squared) {

                result.push_back(object);

                if (
                    max_neighbors > 0 &&
                    result.size() >= max_neighbors
                ) {
                    return true;
                }
            }
        }

        return false;
    };

    // only exist cells scanned
    if (cell_volume > hashtable.size()) {

        for (const auto &entry : hashtable) {

            const Vector3i &key = entry.first;

            if (
                key.x < min_key.x ||
                key.y < min_key.y ||
                key.z < min_key.z ||
                key.x > max_key.x ||
                key.y > max_key.y ||
                key.z > max_key.z
            ) {
                continue;
            }

            if (scan_cell(entry.second)) {
                return result;
            }
        }

        return result;
    }

    // Normal spatial hash sorgusu
    for (int64_t x = min_key.x; x <= max_key.x; ++x) {

        for (int64_t y = min_key.y; y <= max_key.y; ++y) {

            for (int64_t z = min_key.z; z <= max_key.z; ++z) {

                const Vector3i key(
                    static_cast<int32_t>(x),
                    static_cast<int32_t>(y),
                    static_cast<int32_t>(z)
                );

                auto cell_it = hashtable.find(key);

                if (cell_it == hashtable.end()) {
                    continue;
                }

                if (scan_cell(cell_it->second)) {
                    return result;
                }
            }
        }
    }

    return result;
}


TypedArray<Node3D> SpatialHashGrid3D::query_k_nearest(
    const Vector3 &position,
    double radius,
    int64_t k,
    Node3D *exclude
) {

    TypedArray<Node3D> result;

    if (k <= 0 || hashtable.empty()) {
        return result;
    }

    Vector3i min_key;
    Vector3i max_key;

    if (!get_query_bounds(
        position,
        radius,
        min_key,
        max_key
    )) {
        return result;
    }

    const double radius_squared =
        radius * radius;

    const uint64_t exclude_id =
        exclude != nullptr
        ? exclude->get_instance_id()
        : 0;

    // Pair:
    // first  -> squared distance
    // second -> object ID

    using Candidate =
        std::pair<double, uint64_t>;

    // Maximum heap
    std::priority_queue<Candidate> heap;

    const double cell_volume =
        static_cast<double>(
            static_cast<int64_t>(max_key.x)
            - min_key.x + 1
        )
        *
        static_cast<double>(
            static_cast<int64_t>(max_key.y)
            - min_key.y + 1
        )
        *
        static_cast<double>(
            static_cast<int64_t>(max_key.z)
            - min_key.z + 1
        );

    auto scan_cell =
        [&](const std::vector<uint64_t> &objects) {

        for (uint64_t object_id : objects) {

            if (object_id == exclude_id) {
                continue;
            }

            Node3D *object =
                get_valid_object(object_id);

            if (object == nullptr) {
                continue;
            }

            const double distance_squared =
                position.distance_squared_to(
                    object->get_global_position()
                );

            if (
                !std::isfinite(distance_squared) ||
                distance_squared > radius_squared
            ) {
                continue;
            }

            Candidate candidate = {
                distance_squared,
                object_id
            };

            // Heap henüz dolmadıysa ekle
            if (heap.size() < static_cast<uint64_t>(k)) {

                heap.push(candidate);
            }

            // Daha yakın bir nesne bulunduysa
            else if (candidate < heap.top()) {

                heap.pop();

                heap.push(candidate);
            }
        }
    };

    // Çok geniş arama alanları
    if (cell_volume > hashtable.size()) {

        for (const auto &entry : hashtable) {

            const Vector3i &key = entry.first;

            if (
                key.x < min_key.x ||
                key.y < min_key.y ||
                key.z < min_key.z ||
                key.x > max_key.x ||
                key.y > max_key.y ||
                key.z > max_key.z
            ) {
                continue;
            }

            scan_cell(entry.second);
        }
    }

    // spatial hash query
    else {

        for (
            int64_t x = min_key.x;
            x <= max_key.x;
            ++x
        ) {

            for (
                int64_t y = min_key.y;
                y <= max_key.y;
                ++y
            ) {

                for (
                    int64_t z = min_key.z;
                    z <= max_key.z;
                    ++z
                ) {

                    const Vector3i key(
                        static_cast<int32_t>(x),
                        static_cast<int32_t>(y),
                        static_cast<int32_t>(z)
                    );

                    auto cell_it =
                        hashtable.find(key);

                    if (cell_it == hashtable.end()) {
                        continue;
                    }

                    scan_cell(cell_it->second);
                }
            }
        }
    }

    //maxheap results
    std::vector<uint64_t> sorted_ids;

    sorted_ids.reserve(heap.size());

    while (!heap.empty()) {

        sorted_ids.push_back(
            heap.top().second
        );

        heap.pop();
    }

    // read reversed way to sort
    for (
        auto it = sorted_ids.rbegin();
        it != sorted_ids.rend();
        ++it
    ) {

        Node3D *object = get_valid_object(*it);

        if (object != nullptr) {

            result.push_back(object);
        }
    }

    return result;
}



int64_t SpatialHashGrid3D::cleanup_invalid_objects() {

    vector<uint64_t> invalid_ids;

    for (const auto &entry : object_registry) {

        if (get_valid_object(entry.first) == nullptr) {

            invalid_ids.push_back(entry.first);
        }
    }

    for (uint64_t object_id : invalid_ids) {

        remove_by_id(object_id);
    }

    return static_cast<int64_t>(
        invalid_ids.size()
    );
}


void SpatialHashGrid3D::update_all() {

    struct PendingUpdate {

        uint64_t object_id;

        Vector3i new_key;
    };

    std::vector<uint64_t> invalid_ids;

    std::vector<PendingUpdate> updates;

    // detect changes
    for (const auto &entry : object_registry) {

        uint64_t object_id = entry.first;

        Node3D *object =
            get_valid_object(object_id);

        if (object == nullptr) {

            invalid_ids.push_back(object_id);

            continue;
        }

        Vector3i new_key = get_cell_key(
            object->get_global_position()
        );

        if (entry.second.cell_key != new_key) {

            updates.push_back({
                object_id,
                new_key
            });
        }
    }

    // clean up invalid objects
    for (uint64_t object_id : invalid_ids) {

        remove_by_id(object_id);
    }

    // update cells
    for (const auto &update : updates) {

        remove_by_id(update.object_id);

        insert_into_cell(
            update.object_id,
            update.new_key
        );
    }
}



// usage

//func _physics_process(delta: float):
//    grid.update_all()



void SpatialHashGrid3D::_bind_methods(){


ClassDB::bind_method(
        D_METHOD("set_cell_size", "value"),
        &SpatialHashGrid3D::set_cell_size
    );

    ClassDB::bind_method(
        D_METHOD("get_cell_size"),
        &SpatialHashGrid3D::get_cell_size
    );

    ClassDB::bind_method(
        D_METHOD("get_cell_key", "position"),
        &SpatialHashGrid3D::get_cell_key
    );

    ClassDB::bind_method(
        D_METHOD("clear_grid"),
        &SpatialHashGrid3D::clear_grid
    );

    ClassDB::bind_method(
        D_METHOD("get_cell_count"),
        &SpatialHashGrid3D::get_cell_count
    );


    ClassDB::bind_method(
    D_METHOD("register_object", "object"),
    &SpatialHashGrid3D::register_object
);

    ClassDB::bind_method(
        D_METHOD("unregister_object", "object"),
        &SpatialHashGrid3D::unregister_object
    );

    ClassDB::bind_method(
        D_METHOD("update_object", "object"),
        &SpatialHashGrid3D::update_object
    );

    ClassDB::bind_method(
        D_METHOD("has_object", "object"),
        &SpatialHashGrid3D::has_object
    );

    ClassDB::bind_method(
        D_METHOD("get_object_count"),
        &SpatialHashGrid3D::get_object_count
    );

    ClassDB::bind_method(
    D_METHOD(
        "query_radius",
        "position",
        "radius",
        "max_neighbors",
        "exclude"
    ),
    &SpatialHashGrid3D::query_radius,
    DEFVAL(0),
    DEFVAL(Variant())
);

    ClassDB::bind_method(
        D_METHOD(
            "query_k_nearest",
            "position",
            "radius",
            "k",
            "exclude"
        ),
        &SpatialHashGrid3D::query_k_nearest,
        DEFVAL(Variant())
    );

    ClassDB::bind_method(
        D_METHOD("cleanup_invalid_objects"),
        &SpatialHashGrid3D::cleanup_invalid_objects
    );

    ClassDB::bind_method(
        D_METHOD("update_all"),
        &SpatialHashGrid3D::update_all
    );

    ADD_PROPERTY(
        PropertyInfo(Variant::FLOAT, "cell_size"),
        "set_cell_size",
        "get_cell_size"
    );

}

