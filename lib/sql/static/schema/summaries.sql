CREATE TABLE public.daily_summaries (
    user_id      BIGINT NOT NULL,
    summary_date DATE NOT NULL,
    tx_count     BIGINT NOT NULL,
    total_amount BIGINT NOT NULL,
    PRIMARY KEY (user_id, summary_date)
);
