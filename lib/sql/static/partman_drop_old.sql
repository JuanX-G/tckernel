UPDATE partman.part_config
SET
    retention = '3 days',
    retention_keep_table = false,
    infinite_time_partitions = true
WHERE parent_table = 'public.transactions';
