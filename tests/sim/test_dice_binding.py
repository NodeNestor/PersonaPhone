"""DICE chain validation tests — mirrors host/arbiters/tee-broker DiceValidator."""
import pytest
from personaphone.dice import DiceChain, DiceValidator, fresh_dice_for_persona


def test_fresh_dice_has_layers():
    d = fresh_dice_for_persona(0)
    assert len(d.layers) >= 3
    assert b"pvmfw-measurement" in d.layers
    assert b"persona-0" in d.layers


def test_two_personas_have_different_dice():
    a = fresh_dice_for_persona(0)
    b = fresh_dice_for_persona(1)
    assert a.sha256() != b.sha256()


def test_validator_binds_on_validate():
    v = DiceValidator()
    d = fresh_dice_for_persona(7)
    assert v.validate_and_bind(7, d)
    assert v.is_bound(7)
    assert v.dice_for(7) == d.sha256()


def test_validator_rejects_empty_chain():
    v = DiceValidator()
    empty = DiceChain(layers=[])
    assert not v.validate_and_bind(0, empty)
    assert not v.is_bound(0)


def test_persona_a_cannot_steal_persona_b_dice():
    """Even if persona A claims to be persona B, the validator should bind
    against the actual chain delivered with the hello — and the broker
    rejects mismatches at request time. We assert: dice_for(persona) is
    stable for the chain we bound to it."""
    v = DiceValidator()
    da = fresh_dice_for_persona(0)
    db = fresh_dice_for_persona(1)
    v.validate_and_bind(0, da)
    v.validate_and_bind(1, db)
    assert v.dice_for(0) == da.sha256()
    assert v.dice_for(1) == db.sha256()
    assert v.dice_for(0) != v.dice_for(1)
