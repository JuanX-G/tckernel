WITH old_contract AS (
    UPDATE public.contracts
    SET status     = 'transferred',
        updated_at = now()
    WHERE contract_code = $1::UUID
      AND status = 'open'
    RETURNING id, holder_id, instrument, side, units, price, notional_amount, settlement_date
),
new_contract AS (
    INSERT INTO public.contracts (
        holder_id, instrument, side, units, price, settlement_date, parent_contract_id
    )
    SELECT
        $2::BIGINT,
        instrument,
        side,
        units,
        price,
        settlement_date,
        id
    FROM old_contract
    RETURNING id, holder_id, notional_amount, contract_code, parent_contract_id
)
INSERT INTO public.transactions (
    idempotency_key, user_id, contract_id, entry_type, amount, status, memo
)

SELECT
    'transfer-out-' || o.id,
    o.holder_id,
    o.id,
    'transfer_out',
    o.notional_amount,
    'posted',
    'Transferred out to new contract ' || n.id
FROM old_contract o
JOIN new_contract n ON n.parent_contract_id = o.id

UNION ALL

SELECT
    'transfer-in-' || n.id,
    n.holder_id,
    n.id,
    'transfer_in',
    -n.notional_amount,
    'posted',
    'Transferred in from contract ' || o.id
FROM old_contract o
JOIN new_contract n ON n.parent_contract_id = o.id;
