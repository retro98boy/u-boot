/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __SOC_QCOM_REGULATOR_H__
#define __SOC_QCOM_REGULATOR_H__

#include <dm/device.h>
#include <dm/device_compat.h>
#include <power/regulator.h>

/* Track the consumer's vote independently of the hardware enable state. */
struct qcom_supply {
	struct udevice *reg;
	bool voted;
};

static inline int qcom_supply_set(struct qcom_supply *supply, bool enable)
{
	const struct dm_regulator_uclass_plat *plat;
	struct udevice *reg = supply->reg;
	int ret;

	if (!reg || supply->voted == enable)
		return 0;

	/* Reuse an always-on vote across power cycles. */
	plat = dev_get_uclass_plat(reg);
	if (!enable && plat->always_on)
		return 0;

	/*
	 * Fixed and GPIO regulators return -EBUSY after dropping a shared
	 * reference. A busy RPMh controller has not accepted the request.
	 */
	if (plat->type == REGULATOR_TYPE_FIXED || plat->type == REGULATOR_TYPE_GPIO)
		ret = regulator_set_enable_if_allowed(reg, enable);
	else
		ret = regulator_set_enable(reg, enable);

	if (!ret)
		supply->voted = enable;
	else if (!enable)
		dev_warn(reg, "Failed to release supply: %d\n", ret);

	return ret;
}

static inline void qcom_supplies_disable(struct qcom_supply *supplies, int count)
{
	while (count > 0)
		qcom_supply_set(&supplies[--count], false);
}

#endif
