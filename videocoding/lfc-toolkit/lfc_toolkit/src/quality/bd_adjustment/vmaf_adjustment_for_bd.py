from .ssim_adjustment_for_bd import \
    adjust_values_for_bd as ssim_adjust_values_for_bd


def adjust_values_for_bd(value: float) -> float:
    return ssim_adjust_values_for_bd(value / 100)
