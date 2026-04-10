from visualize_new_uav_search_space import visualize_new_uav_search_space

start  = (20, 40)
target = (100, 80)

visualize_new_uav_search_space(
    start,
    target,
    num_dims=30,
    margin_ratio=0.15,
    show_dim_labels=False
)
