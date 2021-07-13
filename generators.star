def ensure_forward_triggering_properties(ctx):
    """
    This callback collects (and removes) `triggered_by_builder` properties from
    the builders, then reverse the relationship and set `triggers` property on
    the corresponding builders.
    """
    build_bucket = ctx.output["cr-buildbucket.cfg"]
    for bucket in build_bucket.buckets:
        triggers = dict()
        for builder in bucket.swarming.builders:
            if builder.properties:
                properties = json.decode(builder.properties)
                trigerrer = properties.pop("triggered_by_builder", None)
                if trigerrer:
                    triggers.setdefault(trigerrer, []).append(builder.name)
                builder.properties = json.encode(properties)
        for builder in bucket.swarming.builders:
            tlist = triggers.get(builder.name, [])
            if tlist:
                properties = json.decode(builder.properties)
                properties["triggers"] = tlist
                builder.properties = json.encode(properties)

lucicfg.generator(ensure_forward_triggering_properties)
