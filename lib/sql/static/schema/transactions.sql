CREATE TABLE public.transactions (
    id              BIGINT GENERATED ALWAYS AS IDENTITY,
    idempotency_key TEXT NOT NULL,
    user_id         BIGINT NOT NULL REFERENCES public.users (id),
    contract_id     BIGINT REFERENCES public.contracts (id),
    entry_type      TEXT NOT NULL
                    CHECK (entry_type IN ('contract_open', 'margin_call', 'settlement',
                                'reversal', 'transfer_out', 'transfer_in',
                                'deposit', 'withdrawal')),
    amount          BIGINT NOT NULL,
    status          TEXT NOT NULL DEFAULT 'posted'
                    CHECK (status IN ('pending', 'posted', 'void')),
    memo            TEXT,
    created_at      TIMESTAMPTZ NOT NULL DEFAULT now(),
    PRIMARY KEY (id, created_at),
    UNIQUE (idempotency_key, created_at)
) PARTITION BY RANGE (created_at);

CREATE INDEX idx_transactions_user_id ON public.transactions (user_id);
CREATE INDEX idx_transactions_contract_id ON public.transactions (contract_id);
