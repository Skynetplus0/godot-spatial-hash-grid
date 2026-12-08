extends Node3D

@onready var grid: SpatialHashGrid3D = $SpatialHashGrid3D


func create_test_object(
	pos: Vector3,
	object_name: String
) -> Node3D:

	var node := Node3D.new()

	node.name = object_name

	add_child(node)

	node.global_position = pos

	grid.register_object(node)

	return node


func _ready():

	grid.clear_grid()
	grid.set_cell_size(2.0)

	var center = create_test_object(
		Vector3.ZERO, "Center"
	)

	var a = create_test_object(
		Vector3(1, 0, 0), "A"
	)

	var b = create_test_object(
		Vector3(2, 0, 0), "B"
	)

	var c = create_test_object(
		Vector3(3, 0, 0), "C"
	)

	var d = create_test_object(
		Vector3(6, 0, 0), "D"
	)

	var e = create_test_object(
		Vector3(-1.5, 0, 0), "E"
	)

	var f = create_test_object(
		Vector3(0, 4, 0), "F"
	)


	# TEST 1: Radius query
	var neighbors = grid.query_radius(
		Vector3.ZERO,
		3.0,
		0,
		center
	)

	assert(neighbors.size() == 4)

	assert(a in neighbors)
	assert(b in neighbors)
	assert(c in neighbors)
	assert(e in neighbors)

	assert(not d in neighbors)
	assert(not f in neighbors)
	assert(not center in neighbors)

	print("TEST 1: Radius query PASSED")


	# TEST 2: Maximum neighbors
	neighbors = grid.query_radius(
		Vector3.ZERO,
		3.0,
		2,
		center
	)

	assert(neighbors.size() == 2)

	print("TEST 2: Max neighbors PASSED")


	# TEST 3: K-nearest query
	var nearest = grid.query_k_nearest(
		Vector3.ZERO,
		5.0,
		3,
		center
	)

	assert(nearest.size() == 3)

	assert(nearest[0] == a)
	assert(nearest[1] == e)
	assert(nearest[2] == b)

	print("TEST 3: K-nearest PASSED")

	for object in nearest:

		print(
			object.name,
			" Distance: ",
			object.global_position.length()
		)


	# TEST 4: Update all
	d.global_position = Vector3(0.5, 0, 0)

	grid.update_all()

	nearest = grid.query_k_nearest(
		Vector3.ZERO,
		5.0,
		1,
		center
	)

	assert(nearest.size() == 1)
	assert(nearest[0] == d)

	print("TEST 4: Update all PASSED")


	# TEST 5: Deleted objects
	a.queue_free()

	await get_tree().process_frame

	var removed = grid.cleanup_invalid_objects()

	assert(removed == 1)

	assert(grid.get_object_count() == 6)

	print("TEST 5: Invalid cleanup PASSED")


	# TEST 6: Empty and invalid queries
	assert(
		grid.query_radius(Vector3.ZERO, -1).is_empty()
	)

	assert(
		grid.query_k_nearest(
			Vector3.ZERO, 5, 0
		).is_empty()
	)

	print("TEST 6: Invalid parameters PASSED")


	# TEST 7: Very large radius
	neighbors = grid.query_radius(
		Vector3.ZERO,
		100000.0,
		0,
		center
	)

	assert(neighbors.size() == 5)

	print("TEST 7: Large radius PASSED")


	# TEST 8: Empty grid
	grid.clear_grid()

	assert(grid.get_object_count() == 0)
	assert(grid.get_cell_count() == 0)

	assert(
		grid.query_radius(Vector3.ZERO, 10).is_empty()
	)

	print("TEST 8: Empty grid PASSED")

	print("-------------------------")
	print("ALL TESTS PASSED")
	print("-------------------------")
