SELECT partman.create_parent(
    p_parent_table := 'public.transactions',
    p_control      := 'created_at',
    p_interval     := '1 day',
    p_premake      := 7
);
