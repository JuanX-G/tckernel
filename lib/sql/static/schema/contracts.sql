CREATE TABLE public.contracts (
    id              BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    holder_id       BIGINT NOT NULL REFERENCES public.users (id),
    instrument      TEXT NOT NULL,                -- e.g., 'WHEAT-DEC26' or 'EUR/PLN'
    side            TEXT NOT NULL CHECK (side IN ('buy', 'sell')),
    units           BIGINT NOT NULL CHECK (units > 0),
    price           BIGINT NOT NULL CHECK (price > 0),   -- price per unit
    notional_amount BIGINT GENERATED ALWAYS AS (units * price) STORED,
    status          TEXT NOT NULL DEFAULT 'open'
                    CHECK (status IN ('open', 'settled', 'cancelled', 'transferred')),
    settlement_date DATE NOT NULL,
    created_at      TIMESTAMPTZ NOT NULL DEFAULT now(),
    updated_at      TIMESTAMPTZ NOT NULL DEFAULT now(),
    contract_code      UUID NOT NULL UNIQUE DEFAULT gen_random_uuid(),
    parent_contract_id BIGINT REFERENCES public.contracts (id)
);

CREATE INDEX idx_contracts_holder_status ON public.contracts (holder_id, status);
CREATE INDEX idx_contracts_parent_id ON public.contracts (parent_contract_id);
