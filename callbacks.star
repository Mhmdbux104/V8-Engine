def ensure_forward_triggering_properties(ctx):
    """
    This callback collects (and removes) `triggered_by` properties from the
    builders, then reverse the relationship and set `triggers` property
    on the corresponding builders
    """
    builde_bucket = ctx.output["cr-buildbucket.cfg"]
    for bucket in builde_bucket.buckets:
        triggers = dict()
        for builder in bucket.swarming.builders:
            if builder.properties:
                properties = json.decode(builder.properties)
                tb_list = properties.pop("triggered_by", [])
                for tb in tb_list:
                    tlist = triggers.get(tb, [])
                    tlist.append(builder.name)
                    triggers[tb] = tlist
                builder.properties = json.encode(properties)
        for builder in bucket.swarming.builders:
            tlist = triggers.get(builder.name, [])
            if tlist:
                properties = json.decode(builder.properties)
                properties["triggers"] = tlist
                builder.properties = json.encode(properties)

lucicfg.generator(ensure_forward_triggering_properties)
